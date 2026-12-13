#!/usr/bin/env python3
"""
Generate three self-contained, zero-clutter editions of the VH96 Ordnance
Neutralization Manual (EASY, NORMAL, HARD) in docs/, using purely in-world
terminology, non-linear subsystem sections, and shared SVG emblem artwork
from firmware/cores3/assets/svg/.

Run:
  python3 docs/build_manuals.py
"""
import os
import re
import subprocess
import tempfile

DOCS_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_DIR = os.path.dirname(DOCS_DIR)
SVG_DIR = os.path.join(REPO_DIR, "firmware", "cores3", "assets", "svg")
GENOS_TTF = os.path.join(REPO_DIR, "assets", "fonts", "Genos-Bold.ttf")
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"

CSS = """
  @page {
    size: letter;
    margin: 0.45in 0.5in;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0;
    font-family: "Helvetica Neue", Helvetica, Arial, sans-serif;
    color: #111;
    background: #fff;
    font-size: 9.4pt;
    line-height: 1.36;
  }
  code, .mono {
    font-family: "Menlo", "Courier New", monospace;
    font-weight: 700;
  }
  .page {
    page-break-after: always;
    position: relative;
  }
  .page:last-child { page-break-after: auto; }

  .doc-header {
    border: 2.5px solid #111;
    padding: 8px 12px;
    margin-bottom: 10px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    background: #f4f5f7;
  }
  .doc-header .title-block h1 {
    margin: 0;
    font-size: 16.5pt;
    letter-spacing: 0.05em;
    font-family: "Menlo", monospace;
    line-height: 1.1;
  }
  .doc-header .title-block h1 .vh-brand {
    font-family: "Genos", "Menlo", sans-serif;
    font-size: 24pt;
    font-weight: 700;
    letter-spacing: 0.08em;
    vertical-align: -2px;
    margin-right: 4px;
  }
  .doc-header .title-block p {
    margin: 2px 0 0;
    font-size: 8.5pt;
    text-transform: uppercase;
    letter-spacing: 0.07em;
    color: #333;
  }
  .doc-header .stamp {
    border: 2.2px solid #111;
    font-family: "Menlo", monospace;
    font-weight: 800;
    font-size: 8.5pt;
    padding: 4px 9px;
    text-align: center;
    letter-spacing: 0.06em;
    line-height: 1.25;
  }
  .stamp-easy { border-color: #15803d; color: #15803d; background: #f0fdf4; }
  .stamp-normal { border-color: #1d4ed8; color: #1d4ed8; background: #eff6ff; }
  .stamp-hard { border-color: #b91c1c; color: #b91c1c; background: #fef2f2; }

  .page-header {
    display: flex;
    justify-content: space-between;
    border-bottom: 2px solid #111;
    padding-bottom: 3px;
    margin-bottom: 9px;
    font-family: "Menlo", monospace;
    font-size: 8pt;
    font-weight: 700;
    text-transform: uppercase;
    color: #333;
  }

  h2 {
    margin: 9px 0 5px;
    padding: 4.5px 9px;
    background: #111;
    color: #fff;
    font-family: "Menlo", monospace;
    font-size: 10.1pt;
    letter-spacing: 0.05em;
    text-transform: uppercase;
  }
  h3 {
    margin: 7px 0 4px;
    font-size: 9.1pt;
    text-transform: uppercase;
    letter-spacing: 0.03em;
    border-bottom: 1px solid #bbb;
    padding-bottom: 2px;
  }
  p { margin: 0 0 6px; }
  ul, ol { margin: 3px 0 7px; padding-left: 18px; }
  li { margin-bottom: 3px; }

  .two-col {
    display: grid;
    grid-template-columns: 1.55fr 1fr;
    gap: 10px;
  }
  .box {
    border: 1.5px solid #222;
    padding: 7px 10px;
    background: #fafafa;
    margin-bottom: 8px;
  }
  .errata {
    border: 2px solid #111;
    border-left: 7px solid #b45309;
    background: #fffbeb;
    padding: 6px 10px;
    margin: 6px 0 8px;
    font-size: 8.9pt;
  }
  .errata b.tag {
    font-family: "Menlo", monospace;
    color: #92400e;
    text-transform: uppercase;
  }
  .callout-red {
    border: 2px solid #991b1b;
    border-left: 7px solid #dc2626;
    background: #fef2f2;
    padding: 6px 10px;
    margin: 6px 0 8px;
    font-size: 8.9pt;
  }
  .callout-red b.tag {
    font-family: "Menlo", monospace;
    color: #991b1b;
    text-transform: uppercase;
  }

  table {
    width: 100%;
    border-collapse: collapse;
    margin: 4px 0 7px;
    font-size: 8.7pt;
  }
  th, td {
    border: 1px solid #333;
    padding: 3.4px 6px;
    text-align: center;
    vertical-align: middle;
  }
  th {
    background: #e5e7eb;
    font-family: "Menlo", monospace;
    font-size: 8pt;
    text-transform: uppercase;
  }
  td.left, th.left { text-align: left; }

  table.compact td, table.compact th {
    padding: 2.2px 4px;
    font-size: 7.9pt;
  }

  .spec-table td { padding: 4px 7px; font-size: 8.8pt; }
  .wave-svg { display: inline-block; vertical-align: middle; }
  .glyph-svg { display: block; margin: 0 auto; }

  .morse-ref {
    display: grid;
    grid-template-columns: repeat(7, 1fr);
    gap: 2.5px;
    font-family: "Menlo", monospace;
    font-size: 7.8pt;
    margin-top: 3px;
    margin-bottom: 6px;
  }
  .morse-ref div {
    border: 1px solid #bbb;
    padding: 2px 4px;
    text-align: center;
    background: #f9fafb;
  }

  .nato-ref {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 4px;
    font-family: "Menlo", monospace;
    font-size: 8.5pt;
    margin-top: 4px;
  }
  .nato-ref div {
    border: 1px solid #bbb;
    padding: 3px 6px;
    background: #f9fafb;
  }

  .stroop-demo {
    display: flex;
    gap: 8px;
    justify-content: center;
    margin: 6px 0;
  }
  .stroop-chip {
    border: 2px solid #111;
    border-top-width: 7px;
    padding: 4px 10px;
    font-family: "Menlo", monospace;
    font-weight: 800;
    font-size: 9pt;
    text-align: center;
  }
  .c-red { border-top-color: #dc2626; }
  .c-blue { border-top-color: #2563eb; }
  .c-green { border-top-color: #16a34a; }
  .c-yellow { border-top-color: #eab308; }

  .footer-note {
    margin-top: 7px;
    border-top: 1px dashed #666;
    padding-top: 4px;
    font-family: "Menlo", monospace;
    font-size: 7.5pt;
    color: #555;
    display: flex;
    justify-content: space-between;
  }
"""

WAVE_SPIKE = '<svg class="wave-svg" width="64" height="22" viewBox="0 0 64 22" fill="none" stroke="#b45309" stroke-width="2"><polyline points="2,11 10,2 18,20 26,2 34,20 42,2 50,20 58,2 62,11"/></svg>'
WAVE_FLAT  = '<svg class="wave-svg" width="64" height="22" viewBox="0 0 64 22" fill="none" stroke="#475569" stroke-width="2"><line x1="2" y1="11" x2="62" y2="11"/></svg>'
WAVE_SQ    = '<svg class="wave-svg" width="64" height="22" viewBox="0 0 64 22" fill="none" stroke="#0284c7" stroke-width="2"><polyline points="2,17 10,17 10,5 22,5 22,17 34,17 34,5 46,5 46,17 58,17 58,5 62,5"/></svg>'
WAVE_DRIFT = '<svg class="wave-svg" width="64" height="22" viewBox="0 0 64 22" fill="none" stroke="#7c3aed" stroke-width="2"><path d="M2,11 C8,3 14,19 22,11 C28,5 34,17 42,11 C48,4 54,18 62,11"/></svg>'


def load_glyph_svg(filename: str, size: int = 38) -> str:
    """Load shared SVG emblem directly from firmware/cores3/assets/svg/ in print black."""
    with open(os.path.join(SVG_DIR, filename), "r", encoding="utf-8") as f:
        s = f.read().strip()
    s = s.replace("#ffffff", "#111")
    s = re.sub(r'width="\d+"', f'width="{size}"', s, count=1)
    s = re.sub(r'height="\d+"', f'height="{size}"', s, count=1)
    s = s.replace("<svg ", '<svg class="glyph-svg" ', 1)
    return s


# All 16 glyphs (0..5 EASY/NORMAL, 0..15 HARD) — exact mirror of config.h & config.js
GLYPHS = [
    ("glyph_0_reticle.svg",   "RETICLE",   "Circle + crosshair + center dot",   "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_1_prism.svg",     "PRISM",     "Triangle + vertical split + dot",   "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_2_trident.svg",   "TRIDENT",   "3-prong fork over bottom bar",      "R&rarr;<b>B</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>R</b>", "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>"),
    ("glyph_3_hourglass.svg", "HOURGLASS", "Mirrored triangles + side ticks",   "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>"),
    ("glyph_4_coil.svg",      "COIL",      "Diamond enclosing zigzag wave",     "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>"),
    ("glyph_5_orbit.svg",     "ORBIT",     "Slashed circle + two corner dots",  "R&rarr;<b>R</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>B</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>"),
    ("glyph_6_anvil.svg",     "ANVIL",     "Trapezoid on pedestal + top dot",   "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>", "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>"),
    ("glyph_7_radar.svg",     "RADAR",     "Twin semi-arcs + sweep needle",     "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_8_shield.svg",    "SHIELD",    "Pointed crest with crossbars",      "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>R</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>B</b>"),
    ("glyph_9_crown.svg",     "CROWN",     "Three-peak crown over base bar",    "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>"),
    ("glyph_10_anchor.svg",   "ANCHOR",    "Ringed shaft + crossbar + arc",     "R&rarr;<b>B</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>R</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_11_eye.svg",      "EYE",       "Almond outline + iris + pupil",     "R&rarr;<b>R</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>B</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>"),
    ("glyph_12_keyhole.svg",  "KEYHOLE",   "Framed circle + tapered slot",      "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>", "R&rarr;<b>B</b> &middot; Y&rarr;<b>Y</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_13_bolt.svg",     "BOLT",      "Lightning zigzag + two side dots",  "R&rarr;<b>B</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>"),
    ("glyph_14_compass.svg",  "COMPASS",   "Four-point star + center dot",      "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>", "R&rarr;<b>Y</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>R</b>"),
    ("glyph_15_tuning.svg",   "TUNING",    "Tuning fork + twin wave arcs",      "R&rarr;<b>Y</b> &middot; Y&rarr;<b>R</b> &middot; B&rarr;<b>B</b>", "R&rarr;<b>R</b> &middot; Y&rarr;<b>B</b> &middot; B&rarr;<b>Y</b>"),
]

MORSE_ROWS = [
    ("−··· &nbsp; −−− &nbsp; −··−", "BOX", "AT", "·− &nbsp; −"),
    ("··· &nbsp; −·− &nbsp; −·−−", "SKY", "IN", "·· &nbsp; −·"),
    ("·− &nbsp; ·−· &nbsp; −−",     "ARM", "ME", "−− &nbsp; ·"),
    ("−·− &nbsp; · &nbsp; −·−−",   "KEY", "NO", "−· &nbsp; −−−"),
    ("·−−· &nbsp; ·· &nbsp; −·",   "PIN", "UP", "··− &nbsp; ·−−·"),
    ("·−· &nbsp; · &nbsp; −··",    "RED", "ON", "−−− &nbsp; −·"),
    ("···· &nbsp; −−− &nbsp; −",   "HOT", "IT", "·· &nbsp; −"),
    ("·−· &nbsp; ··− &nbsp; −·",   "RUN", "GO", "−−· &nbsp; −−−"),
    ("··· &nbsp; · &nbsp; −",      "SET", "HI", "···· &nbsp; ··"),
]

NATO_PHRASES = [
    ("ALPHA &ndash; DELTA &ndash; ECHO",      "4821"),
    ("ALPHA &ndash; SIERRA &ndash; TANGO",    "7309"),
    ("ALPHA &ndash; SIERRA &ndash; VICTOR",   "1954"),
    ("BRAVO &ndash; KILO &ndash; TANGO",      "6042"),
    ("BRAVO &ndash; KILO &ndash; ZULU",       "2718"),
    ("CHARLIE &ndash; HOTEL &ndash; OSCAR",   "8530"),
    ("CHARLIE &ndash; MIKE &ndash; ROMEO",    "3196"),
    ("DELTA &ndash; ECHO &ndash; UNIFORM",    "5407"),
    ("FOXTROT &ndash; GOLF &ndash; LIMA",     "9263"),
    ("FOXTROT &ndash; HOTEL &ndash; WHISKEY", "0685"),
    ("INDIA &ndash; JULIET &ndash; KILO",     "3849"),
    ("LIMA &ndash; MIKE &ndash; NOVEMBER",    "7120"),
    ("OSCAR &ndash; PAPA &ndash; QUEBEC",     "4591"),
    ("ROMEO &ndash; SIERRA &ndash; UNIFORM",  "6374"),
    ("VICTOR &ndash; WHISKEY &ndash; X-RAY",  "8015"),
    ("YANKEE &ndash; ZULU &ndash; ALPHA",     "2468"),
]

NATO_PHONETIC_REF = [
    ("A", "Alpha"), ("B", "Bravo"), ("C", "Charlie"), ("D", "Delta"),
    ("E", "Echo"), ("F", "Foxtrot"), ("G", "Golf"), ("H", "Hotel"),
    ("I", "India"), ("J", "Juliet"), ("K", "Kilo"), ("L", "Lima"),
    ("M", "Mike"), ("N", "November"), ("O", "Oscar"), ("P", "Papa"),
    ("Q", "Quebec"), ("R", "Romeo"), ("S", "Sierra"), ("T", "Tango"),
    ("U", "Uniform"), ("V", "Victor"), ("W", "Whiskey"), ("X", "X-Ray"),
    ("Y", "Yankee"), ("Z", "Zulu"),
]

MORSE_ALPHABET = """
  <div class="morse-ref">
    <div>A <code>·−</code></div><div>B <code>−···</code></div><div>C <code>−·−·</code></div><div>D <code>−··</code></div><div>E <code>·</code></div><div>F <code>··−·</code></div><div>G <code>−−·</code></div>
    <div>H <code>····</code></div><div>I <code>··</code></div><div>J <code>·−−−</code></div><div>K <code>−·−</code></div><div>L <code>·−··</code></div><div>M <code>−−</code></div><div>N <code>−·</code></div>
    <div>O <code>−−−</code></div><div>P <code>·−−·</code></div><div>Q <code>−−·−</code></div><div>R <code>·−·</code></div><div>S <code>···</code></div><div>T <code>−</code></div><div>U <code>··−</code></div>
    <div>V <code>···−</code></div><div>W <code>·−−</code></div><div>X <code>−··−</code></div><div>Y <code>−·−−</code></div><div>Z <code>−−··</code></div><div></div><div></div>
  </div>
"""

EDITIONS = [
    {
        "key": "EASY",
        "filename": "VH96_MANUAL_EASY",
        "subtitle": "VH96 Training Ordnance Series &middot; Field Training Edition",
        "stamp_cls": "stamp-easy",
        "stamp_txt": "TRAINING EDITION<br/>EASY",
        "header_tag": "VH96 // TRAINING EDITION (EASY)",
        "clock": "07:00",
        "max_faults": "5",
        "fault_note": "5th fault detonates the device.",
        "nitro_speed": "&lt; 70°/s",
        "patch_errata": False,
        "simon_rounds": 3,
        "simon_pool": 6,
        "simon_invert": False,
        "dial_stops": 2,
        "dial_hold": "0.7s",
        "dial_homophones": False,
        "dial_net_rev": False,
        "morse_dash_ms": 280,
        "morse_mode": "EASY",
        "stroop_rounds": 3,
        "stroop_symbols": False,
        "stroop_hard_errata": False,
        "voice_enabled": False,
        "voice_usb_rev": False,
        "total_pages": 3,
    },
    {
        "key": "NORMAL",
        "filename": "VH96_MANUAL_NORMAL",
        "subtitle": "VH96 Modular Ordnance Series &middot; Standard Operational Edition",
        "stamp_cls": "stamp-normal",
        "stamp_txt": "OPERATIONAL<br/>NORMAL",
        "header_tag": "VH96 // OPERATIONAL EDITION (NORMAL)",
        "clock": "05:00",
        "max_faults": "5",
        "fault_note": "5th fault detonates the device.",
        "nitro_speed": "&lt; 45°/s",
        "patch_errata": True,
        "simon_rounds": 4,
        "simon_pool": 6,
        "simon_invert": True,
        "dial_stops": 3,
        "dial_hold": "0.85s",
        "dial_homophones": True,
        "dial_net_rev": False,
        "morse_dash_ms": 240,
        "morse_mode": "NORMAL",
        "stroop_rounds": 4,
        "stroop_symbols": True,
        "stroop_hard_errata": False,
        "voice_enabled": True,
        "voice_usb_rev": False,
        "total_pages": 4,
    },
    {
        "key": "HARD",
        "filename": "VH96_MANUAL_HARD",
        "subtitle": "VH96 High-Threat Ordnance Series &middot; Spec-Ops Edition",
        "stamp_cls": "stamp-hard",
        "stamp_txt": "HIGH-THREAT<br/>HARD",
        "header_tag": "VH96 // HIGH-THREAT EDITION (HARD)",
        "clock": "04:00",
        "max_faults": "3",
        "fault_note": "3rd fault detonates the device!",
        "nitro_speed": "&lt; 35°/s",
        "patch_errata": True,
        "simon_rounds": 5,
        "simon_pool": 16,
        "simon_invert": True,
        "dial_stops": 3,
        "dial_hold": "0.85s",
        "dial_homophones": True,
        "dial_net_rev": True,
        "morse_dash_ms": 220,
        "morse_mode": "HARD",
        "stroop_rounds": 5,
        "stroop_symbols": True,
        "stroop_hard_errata": True,
        "voice_enabled": True,
        "voice_usb_rev": True,
        "total_pages": 4,
    },
]


def render_patch_section(ed):
    if not ed["patch_errata"]:
        errata1 = ""
        action_col_th = ""
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><code>TX-5 – RX-F</code></td><td><code>TX-0 – RX-A</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><code>TX-0 – TX-4</code></td><td><code>TX-1 – TX-5</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><code>RX-B – RX-E</code></td><td><code>RX-A – RX-F</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><code>TX-4 – RX-A</code></td><td><code>TX-3 – RX-F</code></td></tr>
        """
        step2_intro = (
            "Once the Probe Lead is seated, the Diagnostic Monitor oscilloscope updates immediately. "
            "<b>Leave the Probe Lead plugged in</b>, then install the matching <b>Shunt Lead</b> below "
            "(if the Probe Lead already occupies either pin, use the Fallback Shunt column):"
        )
        errata2 = ""
    else:
        errata1 = """
  <div class="errata">
    <b class="tag">Field Bulletin (NET+):</b> If <b><code>NET+</code></b> is active on the Underside Data Plate, shift the Probe Lead <b>two columns to the right</b>.<br/>
    <i>Example:</i> <code>MK2</code> &rarr; <code>TX-2–RX-C</code> &middot; <code>MK3</code> &rarr; <code>TX-3–RX-D</code> &middot; <code>MK4</code> &rarr; <code>TX-4–RX-E</code> &middot; <code>MK5</code> &rarr; <code>TX-5–RX-F</code>.
  </div>
        """
        action_col_th = "<th>Probe Lead Action</th>"
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><b>LEAVE</b> seated</td><td><code>TX-5 – RX-F</code></td><td><code>TX-0 – RX-A</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><b>PULL FIRST</b></td><td><code>TX-0 – TX-4</code></td><td><code>TX-1 – TX-5</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><b>LEAVE</b> seated</td><td><code>RX-B – RX-E</code></td><td><code>RX-A – RX-F</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><b>PULL FIRST</b></td><td><code>TX-4 – RX-A</code></td><td><code>TX-3 – RX-F</code></td></tr>
        """
        step2_intro = (
            "Once the Probe Lead is seated, the Diagnostic Monitor oscilloscope updates immediately. "
            "Check whether to <b>LEAVE</b> the Probe Lead seated or <b>PULL</b> it out first, then install the matching <b>Shunt Lead</b>:"
        )
        errata2 = """
  <div class="errata">
    <b class="tag">Field Bulletin (SER+):</b> If <b><code>SER+</code></b> is active on the Underside Data Plate, <b>REVERSE</b> the Probe Lead Action (<i>LEAVE</i> becomes <i>PULL FIRST</i>, and <i>PULL FIRST</i> becomes <i>LEAVE</i>). Whenever the Probe Lead remains seated and occupies either pin of the Shunt Lead, use the Fallback Shunt column instead.
  </div>
        """

    return f"""
  <h2>Diagnostic Bus &amp; Jumper Shunts (TX / RX)</h2>
  <p><i>Applies when the Diagnostic Monitor displays a live oscilloscope grid (<code>AWAITING PROBE</code>).</i> The <code>TX</code> (<code>0–5</code>) / <code>RX</code> (<code>A–F</code>) jumper bus begins <b>empty</b>. First bridge the <b>Probe Lead</b> to trigger a live diagnostic reading, then complete the circuit with the <b>Shunt Lead</b>.</p>

  <h3>Initial Probe Lead</h3>
  <table>
    <thead><tr><th>Underside Data Plate Model</th><th><code>MK2</code></th><th><code>MK3</code></th><th><code>MK4</code></th><th><code>MK5</code></th></tr></thead>
    <tbody>
      <tr><td><b>Probe Lead Bridge</b></td><td><code>TX-0 – RX-A</code></td><td><code>TX-1 – RX-B</code></td><td><code>TX-2 – RX-C</code></td><td><code>TX-3 – RX-D</code></td></tr>
    </tbody>
  </table>
  {errata1}

  <h3>Oscilloscope Resolution &amp; Shunt Lead</h3>
  <p>{step2_intro}</p>
  <table>
    <thead>
      <tr>
        <th class="left">Oscilloscope Reading</th>
        <th>Waveform</th>
        {action_col_th}
        <th>Shunt Lead</th>
        <th>Fallback Shunt<br/><i>(if Probe Lead blocks a pin)</i></th>
      </tr>
    </thead>
    <tbody>
      {rows}
    </tbody>
  </table>
  {errata2}
"""


def render_simon_section(ed):
    pool = GLYPHS[:ed["simon_pool"]]
    if ed["simon_pool"] == 16:
        # Compact 2-column 16-emblem layout so HARD Page 2 fits cleanly on 1 page!
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a cyan schematic emblem and phase status.</i> "
            f"The three illuminated phase keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) flash a growing sequence across <b>{ed['simon_rounds']} rounds</b>. "
            f"Use <b>NORM</b> on even faults (0, 2) or <b>INV</b> on odd faults (1):"
        )
        rows = []
        for i in range(8):
            g1 = pool[i]
            g2 = pool[i + 8]
            svg1 = load_glyph_svg(g1[0], 26)
            svg2 = load_glyph_svg(g2[0], 26)
            rows.append(
                f"<tr>"
                f"<td>{svg1}</td><td class='left'><b>{g1[1]}</b></td><td>{g1[3]}</td><td>{g1[4]}</td>"
                f"<td style='border-left:2px solid #111'>{svg2}</td><td class='left'><b>{g2[1]}</b></td><td>{g2[3]}</td><td>{g2[4]}</td>"
                f"</tr>"
            )
        return f"""
  <h2>Three-Phase Channel Handshake (16-Emblem Registry)</h2>
  <p>{intro}</p>
  <table class="compact">
    <thead>
      <tr>
        <th style="width:34px">Sym</th><th class="left">Name</th><th>NORM (0,2)</th><th>INV (1)</th>
        <th style="width:34px;border-left:2px solid #111">Sym</th><th class="left">Name</th><th>NORM (0,2)</th><th>INV (1)</th>
      </tr>
    </thead>
    <tbody>{''.join(rows)}</tbody>
  </table>
"""

    if not ed["simon_invert"]:
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a steady cyan schematic emblem.</i> "
            f"The three illuminated phase keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) flash a growing sequence across <b>{ed['simon_rounds']} rounds</b>. "
            f"Translate every flashed key using the matching emblem below:"
        )
        thead = """
      <tr>
        <th style="width:62px">Emblem</th>
        <th class="left" style="width:190px">Identifier &amp; Visual Description</th>
        <th>Key Translation</th>
      </tr>
        """
        rows = "\n".join(
            f'<tr><td>{load_glyph_svg(fn, 36)}</td><td class="left"><b>{name}</b><br/><span style="font-size:8pt;color:#444">{desc}</span></td><td>{norm}</td></tr>'
            for fn, name, desc, norm, _ in pool
        )
    else:
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a steady cyan schematic emblem and a phase status.</i> "
            f"The three illuminated phase keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) flash a growing sequence across <b>{ed['simon_rounds']} rounds</b>. "
            f"Use <code>PHASE: NORMAL</code> when the Fault Bar shows an <b>even</b> count (0, 2, 4), or <code>PHASE: INVERTED</code> on an <b>odd</b> count (1, 3):"
        )
        thead = """
      <tr>
        <th style="width:58px">Emblem</th>
        <th class="left" style="width:160px">Identifier &amp; Description</th>
        <th><code>PHASE: NORMAL</code><br/>(Even Faults: 0, 2, 4)</th>
        <th><code>PHASE: INVERTED</code><br/>(Odd Faults: 1, 3)</th>
      </tr>
        """
        rows = "\n".join(
            f'<tr><td>{load_glyph_svg(fn, 36)}</td><td class="left"><b>{name}</b><br/><span style="font-size:8pt;color:#444">{desc}</span></td><td>{norm}</td><td>{inv}</td></tr>'
            for fn, name, desc, norm, inv in pool
        )

    return f"""
  <h2>Three-Phase Channel Handshake</h2>
  <p>{intro}</p>
  <table>
    <thead>{thead}</thead>
    <tbody>{rows}</tbody>
  </table>
"""


def render_dial_section(ed):
    if not ed["dial_homophones"]:
        body = """
  <table>
    <thead><tr><th>Calibration Word</th><th>Dial Action</th><th>Calibration Word</th><th>Dial Action</th></tr></thead>
    <tbody>
      <tr><td><b><code>ALPHA</code></b></td><td>CW <b>to 6</b></td><td><b><code>KILO</code></b></td><td>CW <b>to 21</b></td></tr>
      <tr><td><b><code>BRAVO</code></b></td><td>CCW <b>to 18</b></td><td><b><code>LIMA</code></b></td><td>CCW <b>to 9</b></td></tr>
      <tr><td><b><code>DELTA</code></b></td><td>CW <b>to 12</b></td><td><b><code>OSCAR</code></b></td><td>CW <b>to 15</b></td></tr>
      <tr><td><b><code>ECHO</code></b></td><td>CCW <b>to 3</b></td><td><b><code>TANGO</code></b></td><td>CCW <b>to 0</b></td></tr>
    </tbody>
  </table>
        """
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a single bold calibration word.</i> "
            f"Turn the 24-position Combination Dial in the stated direction (<code>CW</code> or <code>CCW</code>) to the target number and hold for <b>~{ed['dial_hold']}</b> until the tumbler locks (<b>{ed['dial_stops']} stops</b> total). "
            f"<b>Overshot?</b> Back up 1 click past the mark and approach again in the required direction."
        )
        errata = ""
    else:
        tbl_cls = ' class="compact"' if ed["simon_pool"] == 16 else ""
        body = f"""
  <table{tbl_cls}>
    <thead><tr><th>Word</th><th>Dial Action</th><th>Word</th><th>Dial Action</th></tr></thead>
    <tbody>
      <tr><td><b><code>TWO</code></b></td><td>CW <b>to 12</b></td><td><b><code>RIGHT</code></b></td><td>CW <b>8 clicks</b></td></tr>
      <tr><td><b><code>TOO</code></b></td><td>CW <b>10 clicks</b></td><td><b><code>WRITE</code></b></td><td>CCW <b>to 15</b></td></tr>
      <tr><td><b><code>TO</code></b></td><td>CCW <b>6 clicks</b></td><td><b><code>RED</code></b></td><td>CW <b>to 9</b></td></tr>
      <tr><td><b><code>DO</code></b></td><td>CCW <b>to 6</b></td><td><b><code>READ</code></b></td><td>CCW <b>5 clicks</b></td></tr>
      <tr><td><b><code>FOUR</code></b></td><td>CW <b>to 4</b></td><td><b><code>WAIT</code></b></td><td>CCW <b>to 21</b></td></tr>
      <tr><td><b><code>FOR</code></b></td><td>CCW <b>9 clicks</b></td><td><b><code>WEIGHT</code></b></td><td>CW <b>11 clicks</b></td></tr>
      <tr><td><b><code>FORE</code></b></td><td>CW <b>7 clicks</b></td><td><b><code>EIGHT</code></b></td><td>CW <b>to 8</b></td></tr>
      <tr><td><b><code>FLOOR</code></b></td><td>CCW <b>to 18</b></td><td><b><code>ATE</code></b></td><td>CCW <b>12 clicks</b></td></tr>
    </tbody>
  </table>
        """
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a single bold calibration word (confirm exact spelling!).</i> "
            f"Dial each of the <b>{ed['dial_stops']} stops</b> in the stated direction (<code>CW</code> / <code>CCW</code>) and hold <b>~{ed['dial_hold']}</b> until the tumbler locks. "
            f"For <b>\"N clicks\"</b> (relative offset), count clicks from the <b>dim pulsing start mark</b> on the ring. "
            f"<b>Overshot?</b> Back up 1 click past the target and approach again in the required direction."
        )
        errata = ""
        if ed["dial_net_rev"]:
            errata = """
  <div class="callout-red">
    <b class="tag">High-Threat Bulletin (NET+):</b> If <b><code>NET+</code></b> is active on the Underside Data Plate, <b>reverse all dial directions</b> (<code>CW &harr; CCW</code>) for every stop!
  </div>
            """

    return f"""
  <h2>Word Combination Dial</h2>
  <p>{intro}</p>
  {body}
  {errata}
"""


def render_morse_section(ed):
    if ed["morse_mode"] == "EASY":
        instr = (
            f"<i>Applies when the Diagnostic Monitor displays a 3&times;3 callsign matrix and the domed Signal Beacon flashes a repeating 3-letter Morse word (separated by a long dark pause).</i> "
            f"Decode the beacon word below, locate it on the Diagnostic Monitor matrix, and tap the <b>dots &amp; dashes shown inside that cell</b> on the square <b>Transponder Key</b> "
            f"(quick tap = <b>DOT <code>·</code></b> &middot; hold &ge; {ed['morse_dash_ms']} ms = <b>DASH <code>−</code></b> &middot; pause briefly to transmit)."
        )
        extra_box = ""
    elif ed["morse_mode"] == "NORMAL":
        instr = (
            f"<i>Applies when the Diagnostic Monitor displays a 3&times;3 callsign matrix and the domed Signal Beacon flashes a repeating 3-letter Morse word (separated by a long dark pause).</i> "
            f"Decode the beacon word using the table below and tap its <b>Response Pattern</b> on the square <b>Transponder Key</b> "
            f"(quick tap = <b>DOT <code>·</code></b> &middot; hold &ge; {ed['morse_dash_ms']} ms = <b>DASH <code>−</code></b> &middot; pause briefly to transmit)."
        )
        extra_box = ""
    else:
        instr = (
            f"<i>Applies when the Diagnostic Monitor displays a 3&times;3 callsign matrix and the domed Signal Beacon flashes a repeating colored 3-letter Morse word (separated by a long dark pause).</i> "
            f"Tap responses on the square <b>Transponder Key</b> (quick tap = <b>DOT <code>·</code></b> &middot; hold &ge; {ed['morse_dash_ms']} ms = <b>DASH <code>−</code></b> &middot; pause briefly to transmit)."
        )
        extra_box = """
  <div class="callout-red">
    <b class="tag">Beacon Color Offset:</b> Decode the 3-letter beacon word, locate it on the Diagnostic Monitor's <code>3&times;3</code> matrix, then <b>shift 1 cell by the beacon color</b> (never wraps around edges):
    <b>AMBER = UP</b> &middot; <b>GREEN = DOWN</b> &middot; <b>CYAN = LEFT</b> &middot; <b>RED = RIGHT</b>. Transmit the <b>shifted cell's</b> Response Pattern!
  </div>
        """

    rows = "\n".join(
        f"<tr><td><code>{pat}</code></td><td><b>{word}</b></td><td><code>{rep}</code></td><td><code>{tap}</code></td></tr>"
        for pat, word, rep, tap in MORSE_ROWS
    )

    return f"""
  <h2>Radio Signal Transceiver</h2>
  <p>{instr}</p>
  {extra_box}
  <table>
    <thead>
      <tr>
        <th>Beacon Flash Pattern</th>
        <th>Callsign</th>
        <th>Reply Code</th>
        <th>Response Pattern (Transponder Key)</th>
      </tr>
    </thead>
    <tbody>
      {rows}
    </tbody>
  </table>
  {MORSE_ALPHABET}
"""


def render_stroop_section(ed):
    chips = (
        ("SLOT 1", "7", "c-blue"),
        ("SLOT 2", "4" if not ed["stroop_symbols"] else "*", "c-green"),
        ("SLOT 3", "2", "c-red"),
        ("SLOT 4", "9" if not ed["stroop_symbols"] else "#", "c-yellow"),
    )
    chip_html = "\n".join(
        f'<div class="stroop-chip {cls}">{slot}<br/><code>[ {key} ]</code></div>'
        for slot, key, cls in chips
    )
    errata = ""
    if ed["stroop_hard_errata"]:
        errata = """
  <div class="callout-red">
    <b class="tag">High-Threat Bulletin (PAR+):</b> If <b><code>PAR+</code></b> is active on the Underside Data Plate, <b>mirror all Slot positions</b> (<code>Slot 1 &harr; Slot 4</code>, <code>Slot 2 &harr; Slot 3</code>; color-box rules are unaffected). Any incorrect keypad entry resets the override sequence back to Round 1!
  </div>
        """

    return f"""
  <h2>Chromatic Override Keypad</h2>
  <p><i>Applies when the Diagnostic Monitor displays a colored word (<code>RED</code>, <code>BLUE</code>, <code>GREEN</code>, or <code>YELLOW</code>) above four color-framed keypad symbols (<b>Slot 1 &ndash; Slot 4</b>, left to right).</i> Enter the correct key on the 12-key <b>Override Keypad</b> across <b>{ed['stroop_rounds']} rounds</b>.</p>

  <div class="stroop-demo">
    {chip_html}
  </div>

  <div class="box">
    <h3 style="margin-top:0">Priority Logic &mdash; First Matching Rule Applies</h3>
    <ol style="font-size:9.3pt;line-height:1.45">
      <li>If <b>WORD == COLOR</b> <i>(matching trap, e.g., <code>GREEN</code> displayed in GREEN)</i> &rarr; Press <b>Slot 4</b>.</li>
      <li>Else if <b>WORD</b> is <b><code>RED</code></b> &rarr; If <b>COLOR</b> is <b><code>YELLOW</code></b>, press <b>Slot 1</b>; otherwise press the key inside the box matching the <b>COLOR</b>.</li>
      <li>Else if <b>COLOR</b> is <b><code>BLUE</code></b> &rarr; Press <b>Slot 3</b>.</li>
      <li>Else if <b>COLOR</b> is <b><code>GREEN</code></b> &rarr; Press the key inside the box matching the <b>WORD</b>.</li>
      <li>Otherwise &rarr; Press <b>Slot 2</b>.</li>
    </ol>
  </div>
  {errata}
"""


def render_voice_page(ed):
    if not ed["voice_enabled"]:
        return ""
    rows = []
    for i in range(8):
        left = NATO_PHRASES[i]
        right = NATO_PHRASES[i + 8]
        rows.append(
            f"<tr>"
            f"<td class='left'><b><code>{left[0]}</code></b></td><td><b><code>{left[1]}</code></b></td>"
            f"<td class='left' style='border-left:2px solid #111'><b><code>{right[0]}</code></b></td><td><b><code>{right[1]}</code></b></td>"
            f"</tr>"
        )
    nato_cells = "".join(f"<div><b>{k}</b> &mdash; {w}</div>" for k, w in NATO_PHONETIC_REF)
    usb_callout = ""
    if ed["voice_usb_rev"]:
        usb_callout = """
  <div class="callout-red">
    <b class="tag">High-Threat Bulletin (USB+):</b> If <b><code>USB+</code></b> is active on the Underside Data Plate, enter the 4-digit code in <b>REVERSE ORDER</b> (4th digit first, 1st digit last)!
  </div>
        """

    return f"""
<!-- PAGE 4 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>SHORTWAVE NUMBERS STATION</span>
  </div>

  <h2>Shortwave Numbers Station (Radio Receiver)</h2>
  <p><i>Applies when the Diagnostic Monitor displays a shortwave frequency readout (<code>MHz</code>) and signal meter above four blank code slots.</i> Slowly turn the <b>Combination Dial</b> to scan the HF band &mdash; follow the rising signal meter and carrier tuning tone until the receiver achieves <b><code>CARRIER LOCK</code></b>. Listen to the repeating <b>3-word phonetic broadcast</b> (preceded by a 3-note interval chime), locate the exact phrase below, and enter its <b>4-digit code</b> on the <b>Override Keypad</b>.</p>
  <ul>
    <li>Listen carefully to all three words &mdash; several callsigns share identical opening words!</li>
    <li>Press <b><code>*</code></b> to clear typed digits before the 4th entry; press <b><code>#</code></b> to immediately replay the broadcast.</li>
  </ul>

  {usb_callout}

  <h3>Alphabetical Numbers Station Dispatch Table</h3>
  <table>
    <thead>
      <tr>
        <th class="left">3-Word Broadcast Phrase</th><th style="width:62px">Code</th>
        <th class="left" style="border-left:2px solid #111">3-Word Broadcast Phrase</th><th style="width:62px">Code</th>
      </tr>
    </thead>
    <tbody>
      {''.join(rows)}
    </tbody>
  </table>

  <div class="box" style="margin-top:10px">
    <h3 style="margin-top:0">Standard Phonetic Alphabet Quick Reference</h3>
    <div class="nato-ref">{nato_cells}</div>
  </div>

  <div class="footer-note">
    <span>{ed['header_tag']} // SHORTWAVE NUMBERS STATION</span>
    <span>PAGE 4 OF {ed['total_pages']}</span>
  </div>
</section>
"""


def build_html(ed):
    tp = ed["total_pages"]
    font_face = f"""
  @font-face {{
    font-family: "Genos";
    src: url("file://{GENOS_TTF}") format("truetype");
    font-weight: 700;
    font-style: normal;
  }}
"""
    return f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<title>VH96 Ordnance Neutralization Manual — {ed['key']}</title>
<style>{font_face}{CSS}</style>
</head>
<body>

<!-- PAGE 1 -->
<section class="page">
  <div class="doc-header">
    <div class="title-block">
      <h1><span class="vh-brand">VH96</span> // ORDNANCE NEUTRALIZATION MANUAL</h1>
      <p>{ed['subtitle']}</p>
    </div>
    <div class="stamp {ed['stamp_cls']}">{ed['stamp_txt']}</div>
  </div>

  <div class="two-col">
    <div class="box">
      <h3 style="margin-top:0">Chassis Inspection &amp; Handling</h3>
      <ul>
        <li><b>Underside Data Plate:</b> Tilt or flip the casing <b>slowly</b> (&ge; 50&deg;, up to 180&deg; is safe) to read the <b>Model &amp; Lot</b> (e.g. <code>MK4-68</code>) and active <b>Subsystems</b> (<code>SER+/- PAR+/- USB+/- NET+/-</code>).</li>
        <li><b>Agitation Meter (top-right strip):</b> Nitroglycerine dampener sensitive strictly to <b>movement speed / jerk</b>, never static tilt. Moving too quickly drives the meter green &rarr; yellow &rarr; red &rarr; <b>FAULT</b>.</li>
        <li><b>Fault Bar (top-center hazard strip):</b> Tracks accumulated disarmament faults. {ed['fault_note']}</li>
      </ul>
    </div>
    <div class="box">
      <h3 style="margin-top:0">Unit Specifications</h3>
      <table class="spec-table">
        <tbody>
          <tr><td class="left"><b>Detonation Timer</b></td><td><code>{ed['clock']}</code></td></tr>
          <tr><td class="left"><b>Fault Threshold</b></td><td><b>{ed['max_faults']} Faults</b></td></tr>
          <tr><td class="left"><b>Safe Handling Speed</b></td><td><b>{ed['nitro_speed']}</b></td></tr>
          <tr><td class="left"><b>Active Telemetry</b></td><td>Diagnostic Monitor</td></tr>
        </tbody>
      </table>
      <p style="font-size:8.2pt;margin:0;color:#333"><i>Procedure:</i> Have the operator describe the active Diagnostic Monitor screen, then apply the matching subsystem reference.</p>
    </div>
  </div>

  {render_patch_section(ed)}

  <div class="footer-note">
    <span>{ed['header_tag']} // CHASSIS HANDLING &amp; DIAGNOSTIC BUS</span>
    <span>PAGE 1 OF {tp}</span>
  </div>
</section>

<!-- PAGE 2 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>CHANNEL HANDSHAKE &amp; COMBINATION DIAL</span>
  </div>

  {render_simon_section(ed)}
  {render_dial_section(ed)}

  <div class="footer-note">
    <span>{ed['header_tag']} // CHANNEL HANDSHAKE &amp; COMBINATION DIAL</span>
    <span>PAGE 2 OF {tp}</span>
  </div>
</section>

<!-- PAGE 3 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>SIGNAL TRANSCEIVER &amp; OVERRIDE KEYPAD</span>
  </div>

  {render_morse_section(ed)}
  {render_stroop_section(ed)}

  <div class="footer-note">
    <span>{ed['header_tag']} // SIGNAL TRANSCEIVER &amp; OVERRIDE KEYPAD</span>
    <span>PAGE 3 OF {tp}</span>
  </div>
</section>

{render_voice_page(ed)}

</body>
</html>
"""


def main():
    with tempfile.TemporaryDirectory() as tmpdir:
        for ed in EDITIONS:
            html_path = os.path.join(tmpdir, f"{ed['filename']}.html")
            pdf_path = os.path.join(DOCS_DIR, f"{ed['filename']}.pdf")
            with open(html_path, "w", encoding="utf-8") as f:
                f.write(build_html(ed))
            subprocess.run([
                CHROME,
                "--headless=new",
                "--disable-gpu",
                "--no-pdf-header-footer",
                f"--print-to-pdf={pdf_path}",
                f"file://{html_path}",
            ], check=True)
            print(f"Rendered {pdf_path}")


if __name__ == "__main__":
    main()
