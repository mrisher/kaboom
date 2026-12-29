#!/usr/bin/env python3
"""
Generate three self-contained, zero-clutter editions of the VH96 Ordnance
Neutralization Manual (TUTORIAL, NORMAL, HARD) in docs/, written in plain,
full-sentence language for young players (12-15). In-world names are kept but
jargon is avoided: wires are introduced as "wire 1 / wire 2" and every
connection is described with the word "connect" (never "bridge", "shunt", or
"jumper"), pin pairs read "TX-0 to RX-A", and a page-1 glossary re-explains
the terms that remain. Non-linear subsystem sections, shared SVG emblem
artwork from firmware/cores3/assets/svg/.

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
    padding: 1.4px 4px;
    font-size: 7.9pt;
  }
  table.morse-tight td, table.morse-tight th {
    padding: 0.8px 3px;
    font-size: 7.3pt;
    line-height: 1.15;
  }
  table.morse-tight { margin: 2px 0 3px; }

  .keymap {
    border-collapse: collapse;
    display: inline-table;
    vertical-align: middle;
    width: auto;
    font-family: "Menlo", monospace;
    font-size: 7pt;
  }
  .keymap th {
    background: #e5e7eb;
    font-size: 6.6pt;
    padding: 1px 5px;
  }
  .keymap td {
    padding: 1px 5px;
  }
  .keymap th, .keymap td {
    border: 1px solid #999;
    text-align: center;
    line-height: 1.1;
  }
  .keymap-compact th, .keymap-compact td {
    padding: 0.3px 3px;
    font-size: 6.2pt;
  }
  .keymap-compact th { font-size: 5.9pt; }
  .keymap-dual {
    border-collapse: collapse;
    width: 100%;
    margin: 0;
  }
  .keymap-dual th, .keymap-dual td {
    border: 1px solid #999;
    text-align: center;
    padding: 0.5px 2px;
    font-size: 6.4pt;
    line-height: 1.08;
    white-space: nowrap;
  }
  .keymap-dual thead td { background: #f3f4f6; }
  .keymap th, .keymap td { white-space: nowrap; }

  .spec-table td { padding: 2.5px 6px; font-size: 8.5pt; }
  .wave-svg { display: inline-block; vertical-align: middle; }
  .glyph-svg { display: block; margin: 0 auto; }

  .morse-ref {
    display: grid;
    grid-template-columns: repeat(7, 1fr);
    gap: 2px;
    font-family: "Menlo", monospace;
    font-size: 7.4pt;
    margin-top: 2px;
    margin-bottom: 4px;
  }
  .morse-ref div {
    border: 1px solid #bbb;
    padding: 1px 3px;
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

  .glossary {
    margin: 4px 0 0;
    padding-top: 4px;
    border-top: 1px solid #ccc;
    font-size: 7.5pt;
    line-height: 1.4;
    color: #222;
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


def keymap_table(mapping, compact=False, dual=None):
    """'LED / Press' key-translation table for one emblem, LED & Press as rows."""
    cls = " keymap-compact" if compact else " keymap"
    if dual is not None:
        headers = ("R", "Y", "B", "R+Y", "R+B", "Y+B")
        abbr = {"RED": "R", "YELLOW": "Y", "BLUE": "B"}
        values = tuple(abbr.get(c, c) for c in mapping) + tuple(abbr.get(c, c) for c in dual)
        cells = "".join(f"<td>{led}</td>" for led in headers)
        cells2 = "".join(f"<td><b>{press}</b></td>" for press in values)
        return (
            '<table class="keymap-dual">'
            f"<thead><tr>{cells}</tr></thead>"
            f"<tbody><tr>{cells2}</tr></tbody></table>"
        )
    cells = "".join(f"<td>{led}</td>" for led in ("RED", "YELLOW", "BLUE"))
    cells2 = "".join(f"<td><b>{press}</b></td>" for press in mapping)
    return (
        f'<table class="{cls}">'
        f"<thead><tr><th>LED</th>{cells}</tr></thead>"
        f"<tbody><tr><th>Press</th>{cells2}</tr></tbody></table>"
    )


# All 36 glyphs (0..5 TUTORIAL, 0..15 HARD, 16..35 NORMAL) — exact mirror of config.h.
# Each entry: (svg file, name, norm map, invert map) where a map gives the key
# to press for a flashed (RED, YELLOW, BLUE) light.
GLYPHS = [
    ("glyph_0_reticle.svg",   "RETICLE",   ("BLUE",   "RED",   "YELLOW"), ("YELLOW", "BLUE",   "RED")),
    ("glyph_1_prism.svg",     "PRISM",     ("YELLOW", "BLUE",  "RED"),    ("BLUE",   "YELLOW", "RED")),
    ("glyph_2_trident.svg",   "TRIDENT",   ("BLUE",   "YELLOW","RED"),    ("RED",    "BLUE",   "YELLOW")),
    ("glyph_3_hourglass.svg", "HOURGLASS", ("RED",    "BLUE",  "YELLOW"), ("YELLOW", "RED",    "BLUE")),
    ("glyph_4_coil.svg",      "COIL",      ("YELLOW", "RED",   "BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_5_orbit.svg",     "ORBIT",     ("RED",    "YELLOW","BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_6_anvil.svg",     "ANVIL",     ("YELLOW", "BLUE",  "RED"),    ("RED",    "BLUE",   "YELLOW")),
    ("glyph_7_radar.svg",     "RADAR",     ("RED",    "BLUE",  "YELLOW"), ("BLUE",   "YELLOW", "RED")),
    ("glyph_8_shield.svg",    "SHIELD",    ("BLUE",   "RED",   "YELLOW"), ("RED",    "YELLOW", "BLUE")),
    ("glyph_9_crown.svg",     "CROWN",     ("YELLOW", "RED",   "BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_10_anchor.svg",   "ANCHOR",    ("BLUE",   "YELLOW","RED"),    ("YELLOW", "BLUE",   "RED")),
    ("glyph_11_eye.svg",      "EYE",       ("RED",    "YELLOW","BLUE"),   ("YELLOW", "RED",    "BLUE")),
    ("glyph_12_keyhole.svg",  "KEYHOLE",   ("YELLOW", "BLUE",  "RED"),    ("BLUE",   "YELLOW", "RED")),
    ("glyph_13_bolt.svg",     "BOLT",      ("BLUE",   "RED",   "YELLOW"), ("YELLOW", "RED",    "BLUE")),
    ("glyph_14_compass.svg",  "COMPASS",   ("RED",    "BLUE",  "YELLOW"), ("YELLOW", "BLUE",   "RED")),
    ("glyph_15_tuning.svg",   "TUNING",    ("YELLOW", "RED",   "BLUE"),   ("RED",    "BLUE",   "YELLOW")),
    # NORMAL pool (20 glyphs from game-icons abstract set, indices 16..35)
    ("glyph_16_abstract_019.svg", "ABS-019", ("BLUE",   "RED",    "YELLOW"), ("YELLOW", "BLUE",   "RED")),
    ("glyph_17_abstract_008.svg", "ABS-008", ("YELLOW", "BLUE",   "RED"),    ("BLUE",   "YELLOW", "RED")),
    ("glyph_18_abstract_009.svg", "ABS-009", ("BLUE",   "YELLOW", "RED"),    ("RED",    "BLUE",   "YELLOW")),
    ("glyph_19_abstract_042.svg", "ABS-042", ("RED",    "BLUE",   "YELLOW"), ("YELLOW", "RED",    "BLUE")),
    ("glyph_20_abstract_041.svg", "ABS-041", ("YELLOW", "RED",    "BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_21_abstract_030.svg", "ABS-030", ("RED",    "YELLOW", "BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_22_abstract_031.svg", "ABS-031", ("YELLOW", "BLUE",   "RED"),    ("RED",    "BLUE",   "YELLOW")),
    ("glyph_23_abstract_033.svg", "ABS-033", ("RED",    "BLUE",   "YELLOW"), ("BLUE",   "YELLOW", "RED")),
    ("glyph_24_abstract_034.svg", "ABS-034", ("BLUE",   "RED",    "YELLOW"), ("RED",    "YELLOW", "BLUE")),
    ("glyph_25_abstract_023.svg", "ABS-023", ("YELLOW", "RED",    "BLUE"),   ("BLUE",   "RED",    "YELLOW")),
    ("glyph_26_abstract_024.svg", "ABS-024", ("BLUE",   "YELLOW", "RED"),    ("YELLOW", "BLUE",   "RED")),
    ("glyph_27_abstract_010.svg", "ABS-010", ("RED",    "YELLOW", "BLUE"),   ("YELLOW", "RED",    "BLUE")),
    ("glyph_28_abstract_016.svg", "ABS-016", ("YELLOW", "BLUE",   "RED"),    ("BLUE",   "YELLOW", "RED")),
    ("glyph_29_abstract_083.svg", "ABS-083", ("BLUE",   "RED",    "YELLOW"), ("YELLOW", "RED",    "BLUE")),
    ("glyph_30_abstract_058.svg", "ABS-058", ("RED",    "BLUE",   "YELLOW"), ("YELLOW", "BLUE",   "RED")),
    ("glyph_31_abstract_043.svg", "ABS-043", ("YELLOW", "RED",    "BLUE"),   ("RED",    "BLUE",   "YELLOW")),
    ("glyph_32_abstract_001.svg", "ABS-001", ("BLUE",   "YELLOW", "RED"),    ("RED",    "YELLOW", "BLUE")),
    ("glyph_33_abstract_003.svg", "ABS-003", ("RED",    "YELLOW", "BLUE"),   ("BLUE",   "YELLOW", "RED")),
    ("glyph_34_abstract_053.svg", "ABS-053", ("YELLOW", "BLUE",   "RED"),    ("RED",    "YELLOW", "BLUE")),
    ("glyph_35_abstract_095.svg", "ABS-095", ("BLUE",   "RED",    "YELLOW"), ("YELLOW", "BLUE",   "RED")),
    # HARD extension pool (20 glyphs, combined with NORMAL for HARD pool: 16..55)
    ("glyph_36_clover.svg", "CLOVER", ("YELLOW", "BLUE", "RED"), ("RED", "YELLOW", "BLUE")),
    ("glyph_37_clover_spiked.svg", "CLOVER_SPIKE", ("YELLOW", "RED", "BLUE"), ("RED", "BLUE", "YELLOW")),
    ("glyph_38_convergence_target.svg", "CONVERGENCE_", ("YELLOW", "RED", "BLUE"), ("BLUE", "YELLOW", "RED")),
    ("glyph_39_contract.svg", "CONTRACT", ("YELLOW", "BLUE", "RED"), ("BLUE", "RED", "YELLOW")),
    ("glyph_40_death_juice.svg", "DEATH_JUICE", ("RED", "BLUE", "YELLOW"), ("BLUE", "YELLOW", "RED")),
    ("glyph_41_death_skull.svg", "DEATH_SKULL", ("BLUE", "RED", "YELLOW"), ("RED", "BLUE", "YELLOW")),
    ("glyph_42_diamonds_smile.svg", "DIAMONDS_SMI", ("BLUE", "YELLOW", "RED"), ("YELLOW", "RED", "BLUE")),
    ("glyph_43_devil_mask.svg", "DEVIL_MASK", ("YELLOW", "BLUE", "RED"), ("RED", "YELLOW", "BLUE")),
    ("glyph_44_dead_head.svg", "DEAD_HEAD", ("YELLOW", "BLUE", "RED"), ("RED", "BLUE", "YELLOW")),
    ("glyph_45_diablo_skull.svg", "DIABLO_SKULL", ("BLUE", "YELLOW", "RED"), ("YELLOW", "BLUE", "RED")),
    ("glyph_46_desert_skull.svg", "DESERT_SKULL", ("YELLOW", "RED", "BLUE"), ("RED", "BLUE", "YELLOW")),
    ("glyph_47_dripping_blade.svg", "DRIPPING_BLA", ("RED", "YELLOW", "BLUE"), ("RED", "BLUE", "YELLOW")),
    ("glyph_48_dripping_goo.svg", "DRIPPING_GOO", ("BLUE", "RED", "YELLOW"), ("YELLOW", "RED", "BLUE")),
    ("glyph_49_dripping_honey.svg", "DRIPPING_HON", ("RED", "YELLOW", "BLUE"), ("YELLOW", "BLUE", "RED")),
    ("glyph_50_dripping_knife.svg", "DRIPPING_KNI", ("RED", "BLUE", "YELLOW"), ("YELLOW", "BLUE", "RED")),
    ("glyph_51_dripping_star.svg", "DRIPPING_STA", ("YELLOW", "RED", "BLUE"), ("RED", "BLUE", "YELLOW")),
    ("glyph_52_dripping_stone.svg", "DRIPPING_STO", ("BLUE", "YELLOW", "RED"), ("BLUE", "RED", "YELLOW")),
    ("glyph_53_droplets.svg", "DROPLETS", ("RED", "YELLOW", "BLUE"), ("YELLOW", "BLUE", "RED")),
    ("glyph_54_fireflake.svg", "FIREFLAKE", ("BLUE", "RED", "YELLOW"), ("BLUE", "YELLOW", "RED")),
    ("glyph_55_flower_emblem.svg", "FLOWER_EMBLE", ("RED", "BLUE", "YELLOW"), ("BLUE", "RED", "YELLOW")),
]

MORSE_ROWS = [
    ("−··· &nbsp; −−− &nbsp; −··−", "BOX", "B", "−···"),
    ("··· &nbsp; −·− &nbsp; −·−−", "SKY", "S", "···"),
    ("·− &nbsp; ·−· &nbsp; −−",     "ARM", "A", "·−"),
    ("−·− &nbsp; · &nbsp; −·−−",   "KEY", "K", "−·−"),
    ("·−−· &nbsp; ·· &nbsp; −·",   "PIN", "P", "·−−·"),
    ("·−· &nbsp; · &nbsp; −··",    "RED", "R", "·−·"),
    ("···· &nbsp; −−− &nbsp; −",   "HOT", "H", "····"),
    ("·−· &nbsp; ··− &nbsp; −·",   "RUN", "U", "··−"),
    ("··· &nbsp; · &nbsp; −",      "SET", "T", "−"),
    ("−··· &nbsp; ·− &nbsp; −",    "BAT", "",  ""),
    ("−··· &nbsp; ··− &nbsp; ···", "BUS", "",  ""),
    ("−··· &nbsp; ·− &nbsp; −··",  "BAD", "",  ""),
    ("··· &nbsp; ··− &nbsp; −·",   "SUN", "",  ""),
    ("··· &nbsp; · &nbsp; ·−",     "SEA", "",  ""),
    ("·− &nbsp; −· &nbsp; −",      "ANT", "",  ""),
    ("·− &nbsp; ·−· &nbsp; −·−·",  "ARC", "",  ""),
    ("−·− &nbsp; ·· &nbsp; −",     "KIT", "",  ""),
    ("·−−· &nbsp; · &nbsp; −·",    "PEN", "",  ""),
    ("·−−· &nbsp; −−− &nbsp; −",   "POT", "",  ""),
    ("·−−· &nbsp; ·· &nbsp; ·",    "PIE", "",  ""),
    ("·−· &nbsp; ·− &nbsp; ·−−",   "RAW", "",  ""),
    ("·−· &nbsp; ··− &nbsp; −−·",  "RUG", "",  ""),
    ("···· &nbsp; ·− &nbsp; −",    "HAT", "",  ""),
    ("···· &nbsp; ·· &nbsp; −",    "HIT", "",  ""),
]

NATO_PHRASES = [
    ("ALPHA &ndash; DELTA &ndash; ECHO",      "4821"),
    ("ALPHA &ndash; DELTA &ndash; NOVEMBER",  "9146"),
    ("ALPHA &ndash; SIERRA &ndash; TANGO",    "7309"),
    ("ALPHA &ndash; SIERRA &ndash; VICTOR",   "1954"),
    ("BRAVO &ndash; KILO &ndash; TANGO",      "6042"),
    ("BRAVO &ndash; KILO &ndash; ZULU",       "2718"),
    ("BRAVO &ndash; MIKE &ndash; ROMEO",      "5283"),
    ("CHARLIE &ndash; HOTEL &ndash; OSCAR",   "8530"),
    ("CHARLIE &ndash; HOTEL &ndash; WHISKEY", "3672"),
    ("CHARLIE &ndash; MIKE &ndash; ROMEO",    "3196"),
    ("DELTA &ndash; ECHO &ndash; LIMA",       "7054"),
    ("DELTA &ndash; ECHO &ndash; UNIFORM",    "5407"),
    ("DELTA &ndash; GOLF &ndash; KILO",       "1429"),
    ("FOXTROT &ndash; GOLF &ndash; LIMA",     "9263"),
    ("FOXTROT &ndash; GOLF &ndash; MIKE",     "4738"),
    ("FOXTROT &ndash; HOTEL &ndash; WHISKEY", "0685"),
    ("INDIA &ndash; JULIET &ndash; KILO",     "3849"),
    ("INDIA &ndash; JULIET &ndash; PAPA",     "6512"),
    ("INDIA &ndash; NOVEMBER &ndash; SIERRA", "0924"),
    ("LIMA &ndash; MIKE &ndash; NOVEMBER",    "7120"),
    ("LIMA &ndash; MIKE &ndash; QUEBEC",      "2847"),
    ("LIMA &ndash; PAPA &ndash; TANGO",       "8395"),
    ("OSCAR &ndash; PAPA &ndash; QUEBEC",     "4591"),
    ("OSCAR &ndash; PAPA &ndash; SIERRA",     "1260"),
    ("ROMEO &ndash; SIERRA &ndash; UNIFORM",  "6374"),
    ("ROMEO &ndash; SIERRA &ndash; WHISKEY",  "9081"),
    ("ROMEO &ndash; TANGO &ndash; VICTOR",    "5713"),
    ("VICTOR &ndash; WHISKEY &ndash; X-RAY",  "8015"),
    ("VICTOR &ndash; WHISKEY &ndash; ZULU",   "3406"),
    ("YANKEE &ndash; ZULU &ndash; ALPHA",     "2468"),
    ("YANKEE &ndash; ZULU &ndash; FOXTROT",   "7952"),
    ("YANKEE &ndash; ZULU &ndash; NOVEMBER",  "0317"),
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
        "key": "TUTORIAL",
        "filename": "VH96_MANUAL_TUTORIAL",
        "subtitle": "VH96 Training Ordnance Series &middot; Tutorial Edition",
        "stamp_cls": "stamp-easy",
        "stamp_txt": "TUTORIAL<br/>EDITION",
        "header_tag": "VH96 // TUTORIAL EDITION",
        "clock": "07:00",
        "max_faults": "5",
        "fault_note": "5th fault detonates the device.",
        "nitro_speed": "&lt; 25°/s",
        "patch_errata": False,
        "simon_rounds": 3,
        "simon_start": 0,
        "simon_pool": 6,
        "simon_invert": False,
        "dial_stops": 2,
        "dial_hold": "1s",
        "dial_homophones": False,
        "dial_net_rev": False,
        "morse_dash_ms": 280,
        "morse_mode": "TUTORIAL",
        "stroop_rounds": 3,
        "stroop_symbols": False,
        "stroop_hard_errata": False,
        "voice_enabled": False,
        "voice_usb_rev": False,
        "lab_flags": False,
        "lab_twist": False,
        "sliders_flags": False,
        "hiero_ser_map": False,
        "hiero_reverse": False,
        "total_pages": 5,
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
        "nitro_speed": "&lt; 20°/s",
        "patch_errata": True,
        "simon_rounds": 4,
        "simon_start": 16,
        "simon_pool": 20,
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
        "lab_flags": True,
        "lab_twist": False,
        "sliders_flags": False,
        "hiero_ser_map": True,
        "hiero_reverse": False,
        "total_pages": 6,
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
        "nitro_speed": "&lt; 18°/s",
        "patch_errata": True,
        "simon_rounds": 6,
        "simon_start": 16,
        "simon_pool": 40,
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
        "lab_flags": True,
        "lab_twist": True,
        "sliders_flags": True,
        "hiero_ser_map": True,
        "hiero_reverse": True,
        "total_pages": 6,
    },
]


def render_patch_section(ed):
    if not ed["patch_errata"]:
        errata1 = ""
        action_col_th = ""
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><code>TX-5 to RX-F</code></td><td><code>TX-0 to RX-A</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><code>TX-0 to TX-4</code></td><td><code>TX-1 to TX-5</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><code>RX-B to RX-E</code></td><td><code>RX-A to RX-F</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><code>TX-4 to RX-A</code></td><td><code>TX-3 to RX-F</code></td></tr>
        """
        step2_intro = (
            "Plugging in the Probe Lead makes the screen start showing the moving waveform right away. "
            "<b>Leave the Probe Lead where it is</b>, then connect the <b>second wire</b> to the pair of pins in the table. "
            "If a pin is already taken by wire 1, use the <b>Fallback</b> column:"
        )
        errata2 = ""
    else:
        errata1 = """
  <div class="errata">
    <b class="tag">Field Bulletin (NET):</b> If the tag <b><code>NET</code></b> is lit on the Underside Data Plate, use the column <b>two places to the right</b> of your model for the Probe Lead.<br/>
    <i>Example:</i> <code>MK2</code> &rarr; <code>TX-2 to RX-C</code> &middot; <code>MK3</code> &rarr; <code>TX-3 to RX-D</code> &middot; <code>MK4</code> &rarr; <code>TX-4 to RX-E</code> &middot; <code>MK5</code> &rarr; <code>TX-5 to RX-F</code>.
  </div>
        """
        action_col_th = "<th>Probe Lead: keep in or pull out?</th>"
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><b>KEEP IT IN</b></td><td><code>TX-5 to RX-F</code></td><td><code>TX-0 to RX-A</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><b>PULL IT OUT FIRST</b></td><td><code>TX-0 to TX-4</code></td><td><code>TX-1 to TX-5</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><b>KEEP IT IN</b></td><td><code>RX-B to RX-E</code></td><td><code>RX-A to RX-F</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><b>PULL IT OUT FIRST</b></td><td><code>TX-4 to RX-A</code></td><td><code>TX-3 to RX-F</code></td></tr>
        """
        step2_intro = (
            "Now check the table: it shows the waveform to look for, whether to <b>keep the Probe Lead in</b> or <b>pull it out</b>, and which two pins to connect the <b>second wire</b> to. "
            "If a pin is still taken by wire 1, use the <b>Fallback</b> column:"
        )
        errata2 = """
  <div class="errata">
    <b class="tag">Field Bulletin (SER):</b> If <b><code>SER</code></b> is lit on the Underside Data Plate, do the <b>opposite</b> of the Probe Lead column &mdash; swap <i>KEEP IT IN</i> and <i>PULL IT OUT FIRST</i>. If the Probe Lead stays in on a pin the second wire needs, use the Fallback column.
  </div>
        """

    return f"""
  <h2>The Wire Puzzle (TX / RX)</h2>
  <p><i>When it starts:</i> the screen shows the pin board and the words <code>AWAITING PROBE</code>. The pin board has two rows of pins: <code>TX-0</code> to <code>TX-5</code> on top and <code>RX-A</code> to <code>RX-F</code> below. Your job is to connect the right pairs of pins with the two wires, exactly as the tables below say. Start with the <b>Probe Lead</b> (wire 1): find your model in the first table and connect its two pins.</p>

  <h3>Step 1 &mdash; The Probe Lead (first wire)</h3>
  <table>
    <thead><tr><th>Model on the Data Plate</th><th><code>MK2</code></th><th><code>MK3</code></th><th><code>MK4</code></th><th><code>MK5</code></th></tr></thead>
    <tbody>
      <tr><td><b>Connect these pins</b></td><td><code>TX-0 to RX-A</code></td><td><code>TX-1 to RX-B</code></td><td><code>TX-2 to RX-C</code></td><td><code>TX-3 to RX-D</code></td></tr>
    </tbody>
  </table>
  {errata1}

  <h3>Step 2 &mdash; Read the waveform, then connect the second wire</h3>
  <p>{step2_intro}</p>
  <table>
    <thead>
      <tr>
        <th class="left">What the Screen Shows</th>
        <th>Waveform</th>
        {action_col_th}
        <th>Second wire connects</th>
        <th>Fallback pins<br/><i>(if wire 1 is in the way)</i></th>
      </tr>
    </thead>
    <tbody>
      {rows}
    </tbody>
  </table>
  {errata2}
"""


def render_simon_section(ed):
    start = ed.get("simon_start", 0)
    pool = GLYPHS[start:start + ed["simon_pool"]]
    dual_norm = ("BLUE", "YELLOW", "RED")      # R+Y -> B, R+B -> Y, Y+B -> R
    dual_inv  = ("RED", "BLUE", "YELLOW")      # R+Y -> R, R+B -> B, Y+B -> Y

    if ed["simon_pool"] == 40:
        # HARD edition: 40 combined glyphs (20 NORMAL + 20 HARD), no name column.
        # 3-column x 14-row grid with R/Y/B per phase so all 40 glyphs + Dial fit on Page 2.
        intro = (
            "<i>When it starts:</i> the screen shows a cyan schematic emblem and the phase status. "
            "The three glowing keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) blink a pattern that grows by one flash every round &mdash; write the colors down in order. "
            "The <b>Fault Bar</b> decides which column to use: an <b>even</b> count (0, 2) &rarr; <b>N</b> (NORM); an <b>odd</b> count (1) &rarr; <b>I</b> (INV). "
            "Find the screen's emblem below: its key table tells you which key to press for each flashing color:"
        )
        rows = []
        abbr_map = {"RED": "R", "YELLOW": "Y", "BLUE": "B"}
        def mini_ryb(m):
            vals = "".join(f"<td><b>{abbr_map.get(c, c)}</b></td>" for c in m)
            return (
                '<table class="keymap-dual"><thead><tr><td>R</td><td>Y</td><td>B</td></tr></thead>'
                f'<tbody><tr>{vals}</tr></tbody></table>'
            )
        ncols = 3
        nrows = (len(pool) + ncols - 1) // ncols
        for r in range(nrows):
            cells = []
            for c in range(ncols):
                idx = c * nrows + r
                bl = "border-left:2px solid #111;" if c > 0 else ""
                if idx < len(pool):
                    g = pool[idx]
                    svg = load_glyph_svg(g[0], 24)
                    cells.append(
                        f"<td style='{bl}padding:2px'>{svg}</td>"
                        f"<td style='padding:1px 2px'>{mini_ryb(g[2])}</td>"
                        f"<td style='padding:1px 2px'>{mini_ryb(g[3])}</td>"
                    )
                else:
                    cells.append(f"<td style='{bl}padding:2px'></td><td style='padding:1px 2px'></td><td style='padding:1px 2px'></td>")
            rows.append("<tr>" + "".join(cells) + "</tr>")
        return f"""
  <h2>The Flashing-Lights Puzzle &mdash; Three-Phase Channel Handshake (40-Emblem Registry)</h2>
  <p style="margin:2px 0 4px;font-size:8.4pt">{intro}</p>
  <table class="compact" style="font-size:7.2pt">
    <thead>
      <tr>
        <th style="width:30px;padding:1px 2px">Sym</th><th style="padding:1px 2px">NORM (0,2)</th><th style="padding:1px 2px">INV (1)</th>
        <th style="width:30px;border-left:2px solid #111;padding:1px 2px">Sym</th><th style="padding:1px 2px">NORM (0,2)</th><th style="padding:1px 2px">INV (1)</th>
        <th style="width:30px;border-left:2px solid #111;padding:1px 2px">Sym</th><th style="padding:1px 2px">NORM (0,2)</th><th style="padding:1px 2px">INV (1)</th>
      </tr>
    </thead>
    <tbody>{''.join(rows)}</tbody>
  </table>
"""

    if ed["simon_pool"] == 16:
        # Compact 2-column 16-emblem layout so HARD Page 2 fits cleanly on 1 page!
        intro = (
            "<i>When it starts:</i> the screen shows a cyan schematic emblem and the phase status. "
            f"The three glowing keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) blink a pattern that grows by one flash every round &mdash; write the colors down in order. "
            f"The <b>Fault Bar</b> decides which column to use: an <b>even</b> count (0, 2) &rarr; <b>NORM</b>; an <b>odd</b> count (1) &rarr; <b>INV</b>. "
            "Find the screen's emblem below: its key table tells you which key to press for each flashing color:"
        )
        rows = []
        for i in range(8):
            g1 = pool[i]
            g2 = pool[i + 8]
            svg1 = load_glyph_svg(g1[0], 26)
            svg2 = load_glyph_svg(g2[0], 26)
            rows.append(
                f"<tr>"
                f"<td>{svg1}</td><td>{keymap_table(g1[2], True)}</td><td>{keymap_table(g1[3], True)}</td>"
                f"<td style='border-left:2px solid #111'>{svg2}</td><td>{keymap_table(g2[2], True)}</td><td>{keymap_table(g2[3], True)}</td>"
                f"</tr>"
            )
        return f"""
  <h2>The Flashing-Lights Puzzle &mdash; Three-Phase Channel Handshake (16-Emblem Registry)</h2>
  <p>{intro}</p>
  <table class="compact">
    <thead>
      <tr>
        <th style="width:40px">Sym</th><th>NORM (0,2)</th><th>INV (1)</th>
        <th style="width:40px;border-left:2px solid #111">Sym</th><th>NORM (0,2)</th><th>INV (1)</th>
      </tr>
    </thead>
    <tbody>{''.join(rows)}</tbody>
  </table>
"""

    if ed["simon_pool"] == 20 and ed["simon_invert"]:
        # NORMAL edition: 20 glyphs, no name column, per-glyph randomized dual combinations
        # in one table, compact 2-column layout so all 20 emblems fit cleanly on Page 2.
        normal_dual_maps = {
            16: (("RED", "YELLOW", "BLUE"), ("BLUE", "RED", "YELLOW")),
            17: (("YELLOW", "BLUE", "RED"), ("BLUE", "YELLOW", "RED")),
            18: (("BLUE", "RED", "YELLOW"), ("YELLOW", "RED", "BLUE")),
            19: (("RED", "YELLOW", "BLUE"), ("YELLOW", "BLUE", "RED")),
            20: (("BLUE", "YELLOW", "RED"), ("BLUE", "RED", "YELLOW")),
            21: (("RED", "BLUE", "YELLOW"), ("RED", "YELLOW", "BLUE")),
            22: (("BLUE", "RED", "YELLOW"), ("RED", "YELLOW", "BLUE")),
            23: (("RED", "BLUE", "YELLOW"), ("RED", "YELLOW", "BLUE")),
            24: (("RED", "BLUE", "YELLOW"), ("YELLOW", "BLUE", "RED")),
            25: (("YELLOW", "RED", "BLUE"), ("BLUE", "YELLOW", "RED")),
            26: (("RED", "BLUE", "YELLOW"), ("BLUE", "YELLOW", "RED")),
            27: (("BLUE", "RED", "YELLOW"), ("RED", "BLUE", "YELLOW")),
            28: (("BLUE", "YELLOW", "RED"), ("RED", "BLUE", "YELLOW")),
            29: (("YELLOW", "BLUE", "RED"), ("YELLOW", "RED", "BLUE")),
            30: (("RED", "BLUE", "YELLOW"), ("YELLOW", "RED", "BLUE")),
            31: (("YELLOW", "BLUE", "RED"), ("BLUE", "YELLOW", "RED")),
            32: (("BLUE", "RED", "YELLOW"), ("BLUE", "YELLOW", "RED")),
            33: (("RED", "YELLOW", "BLUE"), ("YELLOW", "RED", "BLUE")),
            34: (("YELLOW", "RED", "BLUE"), ("BLUE", "YELLOW", "RED")),
            35: (("RED", "YELLOW", "BLUE"), ("YELLOW", "RED", "BLUE")),
        }
        intro = (
            "<i>When it starts:</i> the screen shows a cyan schematic emblem and the phase status. "
            "The three glowing keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) blink a pattern that grows by one flash every round &mdash; write the colors down in order. "
            "The <b>Fault Bar</b> decides which column to use: an <b>even</b> count (0, 2, 4) &rarr; <code>NORMAL</code>; an <b>odd</b> count (1, 3) &rarr; <code>INVERTED</code>. "
            "Find the emblem below and press the key shown for each single or simultaneous flash:"
        )
        rows = []
        for i in range(10):
            g1 = pool[i]
            g2 = pool[i + 10]
            d1n, d1i = normal_dual_maps.get(start + i, (dual_norm, dual_inv))
            d2n, d2i = normal_dual_maps.get(start + i + 10, (dual_norm, dual_inv))
            svg1 = load_glyph_svg(g1[0], 26)
            svg2 = load_glyph_svg(g2[0], 26)
            rows.append(
                f"<tr>"
                f"<td style='padding:2px'>{svg1}</td><td style='padding:2px'>{keymap_table(g1[2], True, d1n)}</td><td style='padding:2px'>{keymap_table(g1[3], True, d1i)}</td>"
                f"<td style='border-left:2px solid #111;padding:2px'>{svg2}</td><td style='padding:2px'>{keymap_table(g2[2], True, d2n)}</td><td style='padding:2px'>{keymap_table(g2[3], True, d2i)}</td>"
                f"</tr>"
            )
        return f"""
  <h2>The Flashing-Lights Puzzle &mdash; Three-Phase Channel Handshake</h2>
  <p style="margin:2px 0 4px">{intro}</p>
  <table class="compact" style="font-size:7.6pt">
    <thead>
      <tr>
        <th style="width:28px;padding:2px">Sym</th><th style="padding:2px"><code>NORMAL</code> (0,2,4)</th><th style="padding:2px"><code>INVERTED</code> (1,3)</th>
        <th style="width:28px;border-left:2px solid #111;padding:2px">Sym</th><th style="padding:2px"><code>NORMAL</code> (0,2,4)</th><th style="padding:2px"><code>INVERTED</code> (1,3)</th>
      </tr>
    </thead>
    <tbody>{''.join(rows)}</tbody>
  </table>
  <p class="small-note" style="margin:4px 0 2px"><b>Note:</b> If the word <b><code>TALLY</code></b> appears on screen, count how many times the color in the <b>first column, 2nd row</b> appears during the 10 flashes and enter that digit (<b>0&ndash;9</b>) on the keypad.</p>
"""

    if not ed["simon_invert"]:
        intro = (
            "<i>When it starts:</i> the screen shows a steady cyan schematic emblem. "
            f"The three glowing keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) blink a pattern that grows by one flash every round &mdash; watch closely and write the colors down in order. "
            "Then find the screen's emblem in the table below: its key table tells you which key to press for each flashing color:"
        )
        thead = """
      <tr>
        <th style="width:62px">Emblem</th>
        <th>Key Table</th>
      </tr>
        """
        rows = "\n".join(
            f'<tr><td>{load_glyph_svg(fn, 36)}</td><td>{keymap_table(nmap)}</td></tr>'
            for fn, _, nmap, _ in pool
        )
    else:
        intro = (
            "<i>When it starts:</i> the screen shows a cyan schematic emblem and the phase status. "
            f"The three glowing keys (<b>R</b>ed, <b>Y</b>ellow, <b>B</b>lue) blink a pattern that grows by one flash every round &mdash; write the colors down in order. "
            f"The <b>Fault Bar</b> decides which column to use: an <b>even</b> count (0, 2, 4) &rarr; <code>PHASE: NORMAL</code>; an <b>odd</b> count (1, 3) &rarr; <code>PHASE: INVERTED</code>. "
            "Then find the screen's emblem below: its key table tells you which key to press for each flashing color:"
        )
        thead = """
      <tr>
        <th style="width:58px">Emblem</th>
        <th><code>PHASE: NORMAL</code><br/>(Even Faults: 0, 2, 4)</th>
        <th><code>PHASE: INVERTED</code><br/>(Odd Faults: 1, 3)</th>
      </tr>
        """
        rows = "\n".join(
            f'<tr><td>{load_glyph_svg(fn, 36)}</td><td>{keymap_table(nmap)}</td><td>{keymap_table(imap)}</td></tr>'
            for fn, _, nmap, imap in pool
        )

    return f"""
  <h2>The Flashing-Lights Puzzle &mdash; Three-Phase Channel Handshake</h2>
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
            f"<i>When it starts:</i> the screen shows one big bold word. The table below tells you how to set the 24-position dial for each word. "
            f"<b>CW</b> = clockwise (turn right) and <b>CCW</b> = counterclockwise (turn left). Turn to the number shown, then hold for about <b>{ed['dial_hold']}</b> until the dial clicks and locks &mdash; do this for all <b>{ed['dial_stops']} words</b>. "
            f"Turned too far? Go back one click, then come around again from the required direction."
        )
        errata = ""
    else:
        tbl_cls = ' class="compact"' if ed["simon_pool"] in (16, 20, 40) else ""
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
            f"<i>When it starts:</i> the screen shows one big bold word &mdash; read its exact spelling carefully, because sound-alike words have different rules (<code>TOO</code>, <code>TO</code> and <code>TWO</code> are all different!). "
            f"For each of the <b>{ed['dial_stops']} stops</b>, the table says the direction (CW = right, CCW = left) and either a number to turn to (hold <b>~{ed['dial_hold']}</b> until the dial clicks and locks) or <b>&quot;N clicks&quot;</b> &mdash; count that many clicks from the <b>dim pulsing start mark</b> on the ring. "
            f"Turned too far? Go back one click, then come around again from the required direction."
        )
        errata = ""
        if ed["dial_net_rev"]:
            errata = """
  <div class="callout-red">
    <b class="tag">High-Threat Bulletin (NET):</b> If the tag <b><code>NET</code></b> is lit on the Underside Data Plate, turn every dial direction <b>the opposite way</b> for every stop: where the table says CW, turn CCW, and where it says CCW, turn CW!
  </div>
            """

    return f"""
  <h2>Word Combination Dial</h2>
  <p>{intro}</p>
  {body}
  {errata}
"""


def render_morse_section(ed):
    if ed["morse_mode"] == "TUTORIAL":
        instr = (
            f"<i>When it starts:</i> the screen shows a 3&times;3 grid of words and the domed Signal Beacon light blinks a <b>single Morse letter</b> over and over "
            f"(a long dark pause separates each repeat). A <b>short blink = DOT <code>·</code></b>, a <b>long blink (about {ed['morse_dash_ms']} ms) = DASH <code>−</code></b>. "
            f"Look up the letter in the table below and tell your partner the matching <b>Word</b>. "
            f"They find that word in the 3&times;3 grid and tap the dot/dash code printed <i>under that word on the screen</i> on the big square <b>Transponder Key</b> "
            f"(quick tap = dot, hold = dash, pause briefly when finished)."
        )
        extra_box = ""
        rows = "\n".join(
            f"<tr><td><code>{easy_pat}</code></td><td><b>{easy_ltr}</b></td><td><b>{word}</b></td></tr>"
            for _pat, word, easy_ltr, easy_pat in MORSE_ROWS[:9]
        )
        table_head = "<tr><th>Beacon Letter</th><th>Letter</th><th>Tell Your Partner</th></tr>"
        table_cls = ""
    elif ed["morse_mode"] == "NORMAL":
        instr = (
            f"<i>When it starts:</i> the screen shows a 3&times;3 grid of words (drawn from the 24 words below) and the domed Signal Beacon light blinks a <b>3-letter Morse word</b> over and over "
            f"(a long dark pause separates each repeat). A <b>short blink = DOT <code>·</code></b>, a <b>long blink (about {ed['morse_dash_ms']} ms) = DASH <code>−</code></b>. "
            f"Decode the word with the chart below and tell your partner the matching <b>Word</b>. "
            f"They find it in the 3&times;3 grid and tap the dot/dash code printed <i>under that word on the screen</i> on the big square <b>Transponder Key</b> "
            f"(quick tap = dot, hold &ge; {ed['morse_dash_ms']} ms = dash, pause briefly when finished)."
        )
        extra_box = ""
        rows_list = []
        for i in range(12):
            l = MORSE_ROWS[i]
            r = MORSE_ROWS[i + 12]
            rows_list.append(
                f"<tr><td><code>{l[0]}</code></td><td><b>{l[1]}</b></td>"
                f"<td style='border-left:2px solid #111'><code>{r[0]}</code></td><td><b>{r[1]}</b></td></tr>"
            )
        rows = "\n".join(rows_list)
        table_head = (
            "<tr><th>What the Beacon Blinks</th><th>Word</th>"
            "<th style='border-left:2px solid #111'>What the Beacon Blinks</th><th>Word</th></tr>"
        )
        table_cls = ' class="compact"'
    else:
        instr = (
            f"<i>When it starts:</i> the screen shows a 3&times;3 grid of words (drawn from the 24 words below) and the domed Signal Beacon light blinks a <b>3-letter Morse word in color</b>, over and over "
            f"(a long dark pause separates each repeat). Tap your answer on the big square <b>Transponder Key</b> "
            f"(quick tap = DOT <code>·</code> &middot; hold &ge; {ed['morse_dash_ms']} ms = DASH <code>−</code>)."
        )
        extra_box = """
  <div class="callout-red" style="padding:3.5px 8px;margin:3px 0 4px;font-size:8.1pt">
    <b class="tag">Beacon Color Offset:</b> Decode the 3-letter beacon word, find it in the 3&times;3 grid, then <b>move one cell in the direction of the beacon's color</b> (you cannot wrap around the edges):
    <b>AMBER = UP</b> &middot; <b>GREEN = DOWN</b> &middot; <b>CYAN = LEFT</b> &middot; <b>RED = RIGHT</b>. Tap the dot/dash code printed <i>under the cell you land on</i>!
  </div>
        """
        rows_list = []
        for i in range(12):
            l = MORSE_ROWS[i]
            r = MORSE_ROWS[i + 12]
            rows_list.append(
                f"<tr><td><code>{l[0]}</code></td><td><b>{l[1]}</b></td>"
                f"<td style='border-left:2px solid #111'><code>{r[0]}</code></td><td><b>{r[1]}</b></td></tr>"
            )
        rows = "\n".join(rows_list)
        table_head = (
            "<tr><th>What the Beacon Blinks</th><th>Word</th>"
            "<th style='border-left:2px solid #111'>What the Beacon Blinks</th><th>Word</th></tr>"
        )
        table_cls = ' class="morse-tight"'

    return f"""
  <h2>The Blinking-Light Code Puzzle &mdash; Radio Signal Transceiver (Morse)</h2>
  <p>{instr}</p>
  {extra_box}
  <table{table_cls}>
    <thead>
      {table_head}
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
  <div class="callout-red" style="padding:3.5px 8px;margin:4px 0 2px;font-size:8.1pt">
    <b class="tag">High-Threat Bulletin (PAR):</b> If the tag <b><code>PAR</code></b> is lit on the Underside Data Plate, swap the slot positions left-to-right (<code>Slot 1 &harr; Slot 4</code>, <code>Slot 2 &harr; Slot 3</code>) &mdash; the color-box rules stay the same. A wrong key press sends the sequence all the way back to Round 1!
  </div>
        """

    if ed["key"] == "TUTORIAL":
        corner_block = """
  <div class="box">
    <h3 style="margin-top:0">Which key to press &mdash; go down the list, stop at the first match</h3>
    <ol style="font-size:9.3pt;line-height:1.45">
      <li><b>Word and Color are the same</b> <i>(e.g. <code>GREEN</code> in green)</i> &rarr; Press <b>Slot 4</b>.</li>
      <li>Word is <b><code>RED</code></b> &rarr; If Color is <code>YELLOW</code>, press <b>Slot 1</b>; otherwise press the box matching the <b>Color</b>.</li>
      <li>Color is <b><code>BLUE</code></b> &rarr; Press <b>Slot 3</b>.</li>
      <li>Color is <b><code>GREEN</code></b> &rarr; Press the box matching the <b>word</b>.</li>
      <li>Anything else &rarr; Press <b>Slot 2</b>.</li>
    </ol>
  </div>
        """
        intro_tail = f"Read the rules from the top of the list and stop at the <b>first rule that matches</b>. Complete <b>{ed['stroop_rounds']} rounds</b>."
    else:
        corner_block = """
  <div style="display:grid;grid-template-columns:1fr 1fr;gap:6px;margin:4px 0">
    <div style="border:1.25px solid #475569;border-radius:3px;padding:5px 7px;background:#f8fafc">
      <div style="display:flex;align-items:center;gap:6px;margin-bottom:3px">
        <svg viewBox="0 0 44 26" width="38" height="22" style="flex:0 0 auto;border:1px solid #334155;background:#fff"></svg>
        <b style="font-size:8pt">No Shaded Corner &mdash; Classic Rules</b>
      </div>
      <ol style="font-size:7.6pt;line-height:1.35;margin:0;padding-left:15px">
        <li><b>Word and Color are the same</b> &rarr; Press <b>Slot 4</b>.</li>
        <li>Word is <b><code>RED</code></b> &rarr; If Color is <code>YELLOW</code>, press <b>Slot 1</b>; else match the <b>Color</b> box.</li>
        <li>Color is <b><code>BLUE</code></b> &rarr; Press <b>Slot 3</b>.</li>
        <li>Color is <b><code>GREEN</code></b> &rarr; Press the box matching the <b>word</b>.</li>
        <li>Anything else &rarr; Press <b>Slot 2</b>.</li>
      </ol>
    </div>
    <div style="border:1.25px solid #475569;border-radius:3px;padding:5px 7px;background:#f8fafc">
      <div style="display:flex;align-items:center;gap:6px;margin-bottom:3px">
        <svg viewBox="0 0 44 26" width="38" height="22" style="flex:0 0 auto;border:1px solid #334155;background:#fff">
          <polygon points="0,0 13,0 0,13" fill="#334155"/>
        </svg>
        <b style="font-size:8pt">Upper-Left Shaded &mdash; 4&times;4 Slot Grid</b>
      </div>
      <table style="width:100%;border-collapse:collapse;font-size:7.2pt;text-align:center;margin-top:2px">
        <tr><th style="border:1px solid #cbd5e1;background:#e2e8f0;padding:2px">Word \\ Color</th><th style="border:1px solid #cbd5e1;background:#fee2e2;padding:2px">RED</th><th style="border:1px solid #cbd5e1;background:#dbeafe;padding:2px">BLUE</th><th style="border:1px solid #cbd5e1;background:#dcfce7;padding:2px">GRN</th><th style="border:1px solid #cbd5e1;background:#fef9c3;padding:2px">YEL</th></tr>
        <tr><th style="border:1px solid #cbd5e1;background:#fee2e2;padding:2px">RED</th><td style="border:1px solid #cbd5e1;padding:2px"><b>2</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>4</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>1</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>3</b></td></tr>
        <tr><th style="border:1px solid #cbd5e1;background:#dbeafe;padding:2px">BLUE</th><td style="border:1px solid #cbd5e1;padding:2px"><b>3</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>1</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>4</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>2</b></td></tr>
        <tr><th style="border:1px solid #cbd5e1;background:#dcfce7;padding:2px">GREEN</th><td style="border:1px solid #cbd5e1;padding:2px"><b>4</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>2</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>3</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>1</b></td></tr>
        <tr><th style="border:1px solid #cbd5e1;background:#fef9c3;padding:2px">YELLOW</th><td style="border:1px solid #cbd5e1;padding:2px"><b>1</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>3</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>2</b></td><td style="border:1px solid #cbd5e1;padding:2px"><b>4</b></td></tr>
      </table>
    </div>
    <div style="border:1.25px solid #475569;border-radius:3px;padding:5px 7px;background:#f8fafc">
      <div style="display:flex;align-items:center;gap:6px;margin-bottom:3px">
        <svg viewBox="0 0 44 26" width="38" height="22" style="flex:0 0 auto;border:1px solid #334155;background:#fff">
          <polygon points="31,0 44,0 44,13" fill="#334155"/>
        </svg>
        <b style="font-size:8pt">Upper-Right Shaded &mdash; Missing Color</b>
      </div>
      <p style="font-size:8pt;line-height:1.4;margin:2px 0 0">Ignore the box whose border matches the <b>word</b> and the box whose border matches the <b>Color</b>.<br/><br/>Press the <b>leftmost</b> remaining box.</p>
    </div>
    <div style="border:1.25px solid #475569;border-radius:3px;padding:5px 7px;background:#f8fafc">
      <div style="display:flex;align-items:center;gap:6px;margin-bottom:3px">
        <svg viewBox="0 0 44 26" width="38" height="22" style="flex:0 0 auto;border:1px solid #334155;background:#fff">
          <polygon points="0,0 13,0 0,13" fill="#334155"/>
          <polygon points="31,0 44,0 44,13" fill="#334155"/>
        </svg>
        <b style="font-size:8pt">Both Corners Shaded &mdash; Key Check</b>
      </div>
      <p style="font-size:7.8pt;line-height:1.38;margin:2px 0 0">Find the box whose border matches the <b>ink Color</b> and check its key:</p>
      <ul style="font-size:7.7pt;line-height:1.35;margin:3px 0 0;padding-left:15px">
        <li><b>Odd digit</b> (<code>1,3,5,7,9</code>) &rarr; Press <b>that box</b>.</li>
        <li><b>Even digit</b> (<code>0,2,4,6,8</code>) &rarr; Press <b>Slot 2</b>.</li>
        <li><b>Symbol</b> (<code>*</code> or <code>#</code>) &rarr; Press <b>Slot 3</b>.</li>
      </ul>
    </div>
  </div>
        """
        intro_tail = f"Look at which upper corners of the word box have a shaded triangle, then use the matching card below. Complete <b>{ed['stroop_rounds']} rounds</b>."

    return f"""
  <section style="break-inside:avoid;page-break-inside:avoid">
  <h2 style="margin-top:8px">The Color-Word Puzzle &mdash; Chromatic Override Keypad</h2>
  <p style="font-size:8.6pt;margin:3px 0"><i>When it starts:</i> the screen shows a word &mdash; <code>RED</code>, <code>BLUE</code>, <code>GREEN</code>, or <code>YELLOW</code> &mdash; that may be <b>printed in a different Color</b>, above four color-framed keypad symbols (<b>Slot 1 &ndash; Slot 4</b>, left to right). {intro_tail}</p>

  <div class="stroop-demo" style="margin:4px 0">
    {chip_html}
  </div>
  {corner_block}
  {errata}
  </section>
"""


def render_lab_and_sliders_page(ed):
    tp = ed["total_pages"]
    holes = [
        (1, 48, 70), (2, 160, 58), (3, 268, 72),
        (4, 86, 138), (5, 198, 132), (6, 280, 140),
        (7, 56, 206), (8, 166, 200), (9, 262, 202),
    ]
    boards = [
        ("A (MK2)", 3, [(136, 40, 7, 74), (136, 162, 7, 70), (224, 122, 7, 110), (60, 100, 7, 60)]),
        ("B (MK3)", 7, [(128, 40, 7, 96), (128, 180, 7, 52), (220, 116, 66, 7)]),
        ("C (MK4)", 1, [(70, 96, 90, 7), (218, 40, 7, 96), (218, 160, 7, 72), (130, 168, 7, 64)]),
        ("D (MK5)", 5, [(104, 40, 7, 90), (104, 170, 7, 62), (190, 108, 110, 7), (236, 40, 7, 36)]),
    ]
    cards = []
    for title, base_h, walls in boards:
        w_svg = "".join(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="#0f172a"/>' for x, y, w, h in walls)
        h_svg = "".join(
            f'<circle cx="{hx}" cy="{hy}" r="11" fill="#fff" stroke="#111" stroke-width="2"/>'
            f'<text x="{hx}" y="{hy + 4}" text-anchor="middle" font-size="11" font-weight="700" fill="#111">{n}</text>'
            for n, hx, hy in holes
        )
        start_svg = '<circle cx="18" cy="118" r="7" fill="#0284c7" stroke="#0c4a6e" stroke-width="1.5"/>'
        cards.append(
            f'<div style="border:1.5px solid #334155;border-radius:4px;padding:4px;background:#f8fafc">'
            f'<div style="font-size:8pt;font-weight:700;margin-bottom:2px">Course {title} &middot; Base Hole {base_h}</div>'
            f'<svg viewBox="4 34 312 202" width="100%" style="display:block;border:1px solid #94a3b8;background:#fff">{w_svg}{h_svg}{start_svg}</svg>'
            f'</div>'
        )
    grid_html = f'<div style="display:grid;grid-template-columns:1fr 1fr;gap:6px;margin:6px 0">{"".join(cards)}</div>'

    lab_flags_html = (
        '<div class="callout-amber"><b class="tag">Status-Flag Shifts (wrap 1&ndash;9):</b> '
        'Add for each tag lit on the bottom OLED: '
        '<b>SER</b> +1 &middot; <b>PAR</b> +2 &middot; <b>USB</b> +3 &middot; <b>NET</b> +4.</div>'
        if ed["lab_flags"] else
        '<div class="callout-amber"><b class="tag">Training Mode:</b> Ignore bottom-screen status flags for the labyrinth&mdash;use the <b>Base Hole</b> directly.</div>'
    )
    lab_twist_html = (
        '<div class="callout-red"><b class="tag">Strike-Parity Twist (HARD):</b> '
        'Whenever the bomb has an <b>odd</b> number of faults (1, 3, &hellip;), shift the target hole <b>+1</b> (wrap 9 &rarr; 1).</div>'
        if ed["lab_twist"] else ""
    )
    sliders_rule = (
        'Add the bottom-screen flag shifts shown below (wrap <b>1&ndash;5</b>: after 5 comes 1).'
        if ed["sliders_flags"] else
        (
            'Add the single flag adjustment shown below, if that tag is lit on the bottom OLED. '
            'Stop each bar on that exact number (each bar displays 5 consecutive numbers containing its target, with no wrapping).'
            if ed["key"] == "NORMAL" else
            'Stop each bar directly on the exact <b>Base Digit</b> shown below (each bar displays 5 consecutive numbers containing its target). Ignore bottom-screen flags.'
        )
    )
    s_shifts = (
        ("RED Track", "Last digit of LOT", "+1 if SER &middot; +2 if NET"),
        ("YEL Track", "First digit of LOT", "+1 if PAR &middot; +2 if USB"),
        ("BLU Track", "MK series number (2&ndash;5)", "+2 if SER &middot; +1 PAR &middot; +1 USB &middot; +1 NET"),
    ) if ed["sliders_flags"] else (
        (
            ("RED Track", "Last digit of LOT", "+1 if SER"),
            ("YEL Track", "First digit of LOT", "+1 if PAR"),
            ("BLU Track", "MK series number (2&ndash;5)", "+1 if USB"),
        ) if ed["key"] == "NORMAL" else (
            ("RED Track", "Last digit of LOT", "none"),
            ("YEL Track", "First digit of LOT", "none"),
            ("BLU Track", "MK series number (2&ndash;5)", "none"),
        )
    )
    s_rows = "".join(f"<tr><td><b>{t}</b></td><td class='left'>{b}</td><td class='left'>{s}</td></tr>" for t, b, s in s_shifts)

    return f"""
<!-- PAGE 4 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>TILT LABYRINTH &amp; BRAKE INTERLOCK</span>
  </div>

  <h2>The Tilt-Ball Maze &mdash; Conduit Labyrinth</h2>
  <p><i>When it starts:</i> the screen shows a 9-hole maze labeled <b>Course A&ndash;D</b> (based on the bottom-plate model:
    <code>MK2</code>=A &middot; <code>MK3</code>=B &middot; <code>MK4</code>=C &middot; <code>MK5</code>=D).
    Your partner must <b>slowly tilt the whole box</b> to roll the silver ball (blue dot = start) into the <b>target hole</b>. Dropping into the wrong hole causes a fault and resets the ball.</p>
  {lab_flags_html}
  {lab_twist_html}
  {grid_html}

  <h2>The Moving-Bar Puzzle &mdash; Brake Interlock (Sliders)</h2>
  <p><i>When it starts:</i> three color-coded vertical tracks (<b>RED / YEL / BLU</b>) sweep across 5 numbered zones (top to bottom).
    Find each track&rsquo;s target number using the bottom OLED, then tell your partner to press the matching <b>RED, YELLOW, or BLUE physical button</b> while its bar is inside that zone.
    Wrong zone = fault! Lock all three green to clear the stage.</p>
  <p>{sliders_rule}</p>
  <table class="compact">
    <thead><tr><th>Track</th><th class="left">Base Digit</th><th class="left">{'Flag Shifts (wrap 1&ndash;5)' if ed['sliders_flags'] else 'Adjustments'}</th></tr></thead>
    <tbody>{s_rows}</tbody>
  </table>

  <div class="footer-note">
    <span>{ed['header_tag']} // TILT LABYRINTH &amp; BRAKE INTERLOCK</span>
    <span>PAGE 4 OF {tp}</span>
  </div>
</section>
"""


def render_hiero_page(ed):
    import base64
    tp = ed["total_pages"]
    hiero_dir = os.path.normpath(os.path.join(DOCS_DIR, "..", "firmware", "cores3", "assets", "hiero"))
    files = {
        0: ("hiero_00_vulture.png", "VULTURE"),
        1: ("hiero_01_quail.png",   "QUAIL"),
        2: ("hiero_02_foot.png",    "FOOT"),
        3: ("hiero_03_spiral.png",  "SPIRAL"),
        4: ("hiero_04_viper.png",   "VIPER"),
        5: ("hiero_05_owl.png",     "OWL"),
        6: ("hiero_06_water.png",   "WATER"),
        7: ("hiero_07_eye.png",     "EYE"),
        8: ("hiero_08_flax.png",    "FLAX"),
        9: ("hiero_09_sieve.png",   "SIEVE"),
        10: ("hiero_10_jar.png",    "JAR"),
        11: ("hiero_11_cobra.png",  "COBRA"),
    }
    show_labels = (ed["key"] == "TUTORIAL")
    def img_tag(gid):
        fn, label = files[gid]
        with open(os.path.join(hiero_dir, fn), "rb") as f:
            b64 = base64.b64encode(f.read()).decode("ascii")
        if show_labels:
            return f'<img src="data:image/png;base64,{b64}" width="32" height="32" style="vertical-align:middle"/> <span>{label}</span>'
        return f'<img src="data:image/png;base64,{b64}" width="34" height="34" style="vertical-align:middle"/>'

    sets = [
        ("SUN",    [0, 4,  6, 10], [2, 3, 1, 0], [3, 2, 0, 1]),
        ("RIVER",  [1, 2,  7, 11], [1, 3, 0, 2], [2, 0, 3, 1]),
        ("TEMPLE", [3, 5,  8,  9], [3, 2, 1, 0], [1, 3, 0, 2]),
    ]
    tables_html = []
    cell_cls = "left" if show_labels else ""
    for name, glyphs, map_a, map_b in sets:
        if ed["hiero_ser_map"]:
            hdr = "<tr><th>Flashes</th><th>Column A (Default)</th><th>Column B (SER)</th></tr>"
            body = "".join(
                f"<tr><td class='{cell_cls}'>{img_tag(glyphs[i])}</td>"
                f"<td class='{cell_cls}'>{img_tag(glyphs[map_a[i]])}</td>"
                f"<td class='{cell_cls}'>{img_tag(glyphs[map_b[i]])}</td></tr>"
                for i in range(4)
            )
        else:
            hdr = "<tr><th>Flashes</th><th>Tap This Symbol</th></tr>"
            body = "".join(
                f"<tr><td class='{cell_cls}'>{img_tag(glyphs[i])}</td>"
                f"<td class='{cell_cls}'>{img_tag(glyphs[map_a[i]])}</td></tr>"
                for i in range(4)
            )
        tables_html.append(
            f"<h3 style='margin:10px 0 4px'>Cartouche {name}</h3>"
            f"<table class='compact'><thead>{hdr}</thead><tbody>{body}</tbody></table>"
        )

    rule_note = (
        '<div class="callout-amber"><b class="tag">Column Rule:</b> If <b>SER</b> is lit on the bottom OLED, use <b>Column B</b>; otherwise use <b>Column A</b>.</div>'
        if ed["hiero_ser_map"] else
        '<div class="callout-amber"><b class="tag">Training Mode:</b> Always tap the matching symbol shown in the table below.</div>'
    )
    rev_note = (
        '<div class="callout-red"><b class="tag">Reverse Order (HARD):</b> Translate every symbol that flashes, then tap your answers in <b>REVERSE order</b> (last-to-first)!</div>'
        if ed["hiero_reverse"] else ""
    )

    return f"""
<!-- PAGE 5 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>CARTOUCHE SYMBOLS (HIEROGLYPH SIMON)</span>
  </div>

  <h2>The Hieroglyph Sequence &mdash; Cartouche (2&times;2 Touchscreen)</h2>
  <p><i>When it starts:</i> the screen shows a 2&times;2 grid of four Egyptian hieroglyphs labeled <b>CARTOUCHE SUN</b>, <b>RIVER</b>, or <b>TEMPLE</b>.
    Tiles flash gold one by one in a growing pattern (<code>{'3&rarr;4&rarr;5&rarr;6' if ed['hiero_reverse'] else ('2&rarr;3&rarr;4' if ed['hiero_ser_map'] else '1&rarr;2&rarr;3')}</code>).
    For each flashed symbol, look up the matching symbol below and tell your partner which tile to <b>tap on the touchscreen</b>. Wrong tap = fault!</p>
  {rule_note}
  {rev_note}
  {''.join(tables_html)}

  <div class="footer-note">
    <span>{ed['header_tag']} // CARTOUCHE SYMBOLS (HIEROGLYPH SIMON)</span>
    <span>PAGE 5 OF {tp}</span>
  </div>
</section>
"""


def render_voice_page(ed):
    if not ed["voice_enabled"]:
        return ""
    rows = []
    half = len(NATO_PHRASES) // 2
    for i in range(half):
        left = NATO_PHRASES[i]
        right = NATO_PHRASES[i + half]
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
    <b class="tag">High-Threat Bulletin (USB):</b> If the tag <b><code>USB</code></b> is lit on the Underside Data Plate, type the 4-digit code in <b>reverse order</b> (4th digit first, 1st digit last)!
  </div>
        """

    return f"""
<!-- PAGE 6 -->
<section class="page">
  <div class="page-header">
    <span>{ed['header_tag']}</span>
    <span>SHORTWAVE NUMBERS STATION</span>
  </div>

  <h2>Shortwave Numbers Station (Radio Receiver)</h2>
  <p><i>When it starts:</i> the screen shows a shortwave frequency readout (<code>MHz</code>) and a signal meter above four empty code slots. Turn the <b>Combination Dial</b> slowly to tune the radio &mdash; follow the rising signal meter and the steady tuning tone until the screen says <b><code>CARRIER LOCK</code></b>. A voice then reads a <b>3-word broadcast</b> (after a 3-note chime). Listen to all three words, find the exact phrase in the table below, and type its <b>4-digit code</b> into the <b>Override Keypad</b>.</p>
  <ul>
    <li>Several phrases start with the same word &mdash; listen to all three words before typing!</li>
    <li>Typed a wrong digit? Press <b><code>*</code></b> to clear it before the 4th entry; press <b><code>#</code></b> to hear the broadcast again.</li>
  </ul>

  {usb_callout}

  <h3>Alphabetical Numbers Station Dispatch Table</h3>
  <table class="compact">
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
    <span>PAGE 6 OF {ed['total_pages']}</span>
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
        <li><b>Underside Data Plate:</b> Turn the bomb upside down &mdash; <b>slowly</b> &mdash; and read the screen on the bottom. The large <b>blue</b> line shows the <b>Model &amp; Lot</b> (like <code>MK4-68</code>). The <b>yellow</b> top strip shows whichever modifier tags are active (<code>SER</code> <code>PAR</code> <code>USB</code> <code>NET</code>) in fixed slots; blank slots are off. Each lit tag switches on the matching <b>Field Bulletin</b> rule in this manual.</li>
        <li><b>Agitation Meter (top-right strip):</b> This meter only cares about <b>how fast you move the bomb</b> &mdash; it does not care how you tilt or hold it. Whip it around too fast and the bar climbs green &rarr; yellow &rarr; red &rarr; <b>FAULT</b>. Handle it gently and carry it slowly.</li>
        <li><b>Fault Bar (top-center hazard strip):</b> A strike counter for mistakes. {ed['fault_note']}</li>
      </ul>
    </div>
    <div class="box">
      <h3 style="margin-top:0">Unit Specifications</h3>
      <table class="spec-table">
        <tbody>
          <tr><td class="left"><b>Detonation Timer</b></td><td><code>{ed['clock']}</code></td></tr>
          {'<tr><td class="left"><b>Puzzles to Clear</b></td><td><b>5 Random Modules</b></td></tr>' if ed['key'] == 'NORMAL' else ''}
          <tr><td class="left"><b>Fault Threshold</b></td><td><b>{ed['max_faults']} Faults</b></td></tr>
          <tr><td class="left"><b>Safe Handling Speed</b></td><td><b>{ed['nitro_speed']}</b></td></tr>
          <tr><td class="left"><b>Active Telemetry</b></td><td>Diagnostic Monitor</td></tr>
        </tbody>
      </table>
      <p style="font-size:8.2pt;margin:0;color:#333"><i>How to use this manual:</i> One person describes what the bomb's screen is showing, and the other finds the matching section below and follows its steps.</p>
      <p class="glossary"><b>Words this manual uses:</b>
        a <b>lead</b> is a wire with a plug on each end &middot;
        <b>TX</b> and <b>RX</b> are the two rows of pins you connect wires to &middot;
        <b>CW</b> = clockwise (right) &middot;
        <b>CCW</b> = counterclockwise (left) &middot;
        a <b>fault</b> = a strike for a mistake.
        <br/><i>Every puzzle:</i> the screen shows something &rarr; find it in a table &rarr; do what it says.</p>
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

{render_lab_and_sliders_page(ed)}
{render_hiero_page(ed)}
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
