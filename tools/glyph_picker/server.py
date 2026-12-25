#!/usr/bin/env python3
"""Local web server for picking flashing-lights puzzle glyphs from game-icons.

Reads and writes labeled selection sets to glyph_selection.json in the same directory.
Uses only Python standard library modules.
"""

from __future__ import annotations

import argparse
import gzip
import json
import os
import tempfile
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
INDEX_HTML = HERE / "index.html"
CONFIG_FILE = HERE / "glyph_selection.json"
CACHE_DIR = HERE / "cache"
CACHE_FILE = CACHE_DIR / "game_icons.json"
ICONS_URL = "https://cdn.jsdelivr.net/npm/@iconify-json/game-icons/icons.json"

DEFAULT_SET_LABEL = "Default"
DEFAULT_CONFIG: dict[str, Any] = {
    "source": "game-icons",
    "sourceUrl": "https://allsvgicons.com/pack/game-icons/",
    "activeSet": DEFAULT_SET_LABEL,
    "sets": [{"label": DEFAULT_SET_LABEL, "selected": []}],
}


def ensure_icons_cache() -> bytes:
    """Return raw JSON bytes of the game-icons dataset, downloading if missing."""
    if not CACHE_FILE.exists():
        CACHE_DIR.mkdir(parents=True, exist_ok=True)
        print(f"Downloading game-icons dataset from {ICONS_URL} ...")
        req = urllib.request.Request(ICONS_URL, headers={"User-Agent": "vh96-glyph-picker/1.0"})
        with urllib.request.urlopen(req, timeout=30) as resp:
            data = resp.read()
        tmp = CACHE_FILE.with_suffix(".tmp")
        tmp.write_bytes(data)
        tmp.replace(CACHE_FILE)
        print(f"Cached {len(data):,} bytes to {CACHE_FILE}")
    return CACHE_FILE.read_bytes()


def _dedupe_strings(items: Any) -> list[str]:
    if not isinstance(items, list):
        return []
    seen: set[str] = set()
    out: list[str] = []
    for item in items:
        if isinstance(item, str) and item not in seen:
            seen.add(item)
            out.append(item)
    return out


def normalize_config(data: Any) -> dict[str, Any]:
    if not isinstance(data, dict):
        return json.loads(json.dumps(DEFAULT_CONFIG))

    raw_sets = data.get("sets")
    sets: list[dict[str, Any]] = []
    if isinstance(raw_sets, list) and len(raw_sets) > 0:
        seen_labels: set[str] = set()
        for idx, s in enumerate(raw_sets):
            if not isinstance(s, dict):
                continue
            label = str(s.get("label", "")).strip() or f"Set {idx + 1}"
            base = label
            n = 2
            while label in seen_labels:
                label = f"{base} ({n})"
                n += 1
            seen_labels.add(label)
            sets.append({
                "label": label,
                "selected": _dedupe_strings(s.get("selected", [])),
            })
    else:
        # Backwards-compatible migration from legacy flat {"selected": [...]} format.
        legacy_label = str(data.get("label", "")).strip() or DEFAULT_SET_LABEL
        sets = [{
            "label": legacy_label,
            "selected": _dedupe_strings(data.get("selected", [])),
        }]

    if not sets:
        sets = [{"label": DEFAULT_SET_LABEL, "selected": []}]

    active_set = str(data.get("activeSet", "")).strip()
    valid_labels = [s["label"] for s in sets]
    if active_set not in valid_labels:
        active_set = valid_labels[0]

    payload: dict[str, Any] = {
        "source": str(data.get("source", DEFAULT_CONFIG["source"])),
        "sourceUrl": str(data.get("sourceUrl", DEFAULT_CONFIG["sourceUrl"])),
        "activeSet": active_set,
        "sets": sets,
    }
    if "notes" in data and isinstance(data["notes"], str) and data["notes"].strip():
        payload["notes"] = data["notes"]
    return payload


def read_config() -> dict[str, Any]:
    if not CONFIG_FILE.exists():
        return write_config(DEFAULT_CONFIG)
    try:
        data = json.loads(CONFIG_FILE.read_text(encoding="utf-8"))
    except Exception as exc:
        print(f"Warning: could not parse {CONFIG_FILE}: {exc}")
        return json.loads(json.dumps(DEFAULT_CONFIG))
    return normalize_config(data)


def write_config(data: dict[str, Any]) -> dict[str, Any]:
    payload = normalize_config(data)
    CONFIG_FILE.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(payload, indent=2) + "\n"
    fd, tmp_name = tempfile.mkstemp(prefix=".glyph_selection_", suffix=".tmp", dir=str(CONFIG_FILE.parent))
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as tmp_f:
            tmp_f.write(text)
        os.replace(tmp_name, CONFIG_FILE)
    finally:
        if os.path.exists(tmp_name):
            os.unlink(tmp_name)
    return payload


# Loaded once at startup for fast responses.
_ICONS_RAW: bytes = b""
_ICONS_GZIP: bytes = b""


class Handler(BaseHTTPRequestHandler):
    def log_message(self, format: str, *args: Any) -> None:
        if self.command == "POST" or (args and str(args[1]).startswith(("4", "5"))):
            super().log_message(format, *args)

    def _send_bytes(self, code: int, body: bytes, content_type: str, extra_headers: dict[str, str] | None = None) -> None:
        self.send_response(code)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        if extra_headers:
            for k, v in extra_headers.items():
                self.send_header(k, v)
        self.end_headers()
        self.wfile.write(body)

    def _send_json(self, code: int, obj: Any) -> None:
        body = (json.dumps(obj, indent=2) + "\n").encode("utf-8")
        self._send_bytes(code, body, "application/json; charset=utf-8")

    def do_GET(self) -> None:
        path = self.path.split("?", 1)[0]
        if path in ("/", "/index.html"):
            self._send_bytes(200, INDEX_HTML.read_bytes(), "text/html; charset=utf-8")
            return

        if path == "/api/config":
            cfg = read_config()
            cfg["_configPath"] = str(CONFIG_FILE)
            self._send_json(200, cfg)
            return

        if path == "/api/icons":
            accept_enc = self.headers.get("Accept-Encoding", "")
            if "gzip" in accept_enc and _ICONS_GZIP:
                self._send_bytes(
                    200,
                    _ICONS_GZIP,
                    "application/json; charset=utf-8",
                    {"Content-Encoding": "gzip", "Cache-Control": "private, max-age=3600"},
                )
            else:
                self._send_bytes(
                    200,
                    _ICONS_RAW,
                    "application/json; charset=utf-8",
                    {"Cache-Control": "private, max-age=3600"},
                )
            return

        self._send_json(404, {"error": "Not found"})

    def do_POST(self) -> None:
        path = self.path.split("?", 1)[0]
        if path != "/api/config":
            self._send_json(404, {"error": "Not found"})
            return

        length_str = self.headers.get("Content-Length", "0")
        try:
            length = int(length_str)
            raw = self.rfile.read(length)
            payload = json.loads(raw.decode("utf-8"))
            if not isinstance(payload, dict):
                raise ValueError("JSON body must be an object")
        except Exception as exc:
            self._send_json(400, {"error": f"Invalid JSON: {exc}"})
            return

        saved = write_config(payload)
        saved["_configPath"] = str(CONFIG_FILE)
        self._send_json(200, saved)


def main() -> None:
    global _ICONS_RAW, _ICONS_GZIP

    parser = argparse.ArgumentParser(description="Local game-icons glyph picker server")
    parser.add_argument("--port", type=int, default=8765, help="Port to listen on (default: 8765)")
    parser.add_argument("--host", default="127.0.0.1", help="Host interface (default: 127.0.0.1)")
    args = parser.parse_args()

    _ICONS_RAW = ensure_icons_cache()
    _ICONS_GZIP = gzip.compress(_ICONS_RAW, compresslevel=5)

    cfg = read_config()
    server = ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"VH-96 Glyph Picker running at http://{args.host}:{args.port}/")
    print(f"Config file: {CONFIG_FILE} ({len(cfg['sets'])} set(s), active: '{cfg['activeSet']}')")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down.")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
