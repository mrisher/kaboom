#!/usr/bin/env python3
"""
Generate three self-contained, zero-clutter editions of the TM-31 Ordnance
Neutralization Manual (EASY, NORMAL, HARD) in docs/, using purely in-world
terminology and non-linear subsystem sections.

Run:
  python3 docs/build_manuals.py
"""
import os
import subprocess
import tempfile

DOCS_DIR = os.path.dirname(os.path.abspath(__file__))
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
    font-size: 9.5pt;
    line-height: 1.38;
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
    font-size: 15.5pt;
    letter-spacing: 0.05em;
    font-family: "Menlo", monospace;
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
    margin-bottom: 10px;
    font-family: "Menlo", monospace;
    font-size: 8pt;
    font-weight: 700;
    text-transform: uppercase;
    color: #333;
  }

  h2 {
    margin: 10px 0 6px;
    padding: 4.5px 9px;
    background: #111;
    color: #fff;
    font-family: "Menlo", monospace;
    font-size: 10.2pt;
    letter-spacing: 0.05em;
    text-transform: uppercase;
  }
  h3 {
    margin: 8px 0 4px;
    font-size: 9.2pt;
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
    font-size: 9pt;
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
    font-size: 9pt;
  }
  .callout-red b.tag {
    font-family: "Menlo", monospace;
    color: #991b1b;
    text-transform: uppercase;
  }

  table {
    width: 100%;
    border-collapse: collapse;
    margin: 4px 0 8px;
    font-size: 8.8pt;
  }
  th, td {
    border: 1px solid #333;
    padding: 3.6px 6px;
    text-align: center;
    vertical-align: middle;
  }
  th {
    background: #e5e7eb;
    font-family: "Menlo", monospace;
    font-size: 8.1pt;
    text-transform: uppercase;
  }
  td.left, th.left { text-align: left; }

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
    margin-top: 8px;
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

GLYPHS = [
    ("RETICLE", "Circle + crosshair + center dot",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round"><circle cx="32" cy="32" r="20"/><line x1="6" y1="32" x2="23" y2="32"/><line x1="41" y1="32" x2="58" y2="32"/><line x1="32" y1="6" x2="32" y2="23"/><line x1="32" y1="41" x2="32" y2="58"/><circle cx="32" cy="32" r="3.5" fill="#111"/></svg>',
     "Red &rarr; <b>BLUE</b> &middot; Yel &rarr; <b>RED</b> &middot; Blu &rarr; <b>YEL</b>",
     "Red &rarr; <b>YEL</b> &middot; Yel &rarr; <b>BLUE</b> &middot; Blu &rarr; <b>RED</b>"),
    ("PRISM", "Triangle + vertical split + top dot",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round"><polygon points="32,15 54,52 10,52"/><line x1="32" y1="15" x2="32" y2="52"/><circle cx="32" cy="8" r="3.2" fill="#111"/></svg>',
     "Red &rarr; <b>YEL</b> &middot; Yel &rarr; <b>BLUE</b> &middot; Blu &rarr; <b>RED</b>",
     "Red &rarr; <b>BLUE</b> &middot; Yel &rarr; <b>YEL</b> &middot; Blu &rarr; <b>RED</b>"),
    ("TRIDENT", "3-prong fork over bottom bar",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round"><polyline points="15,12 15,34 49,34 49,12"/><line x1="32" y1="8" x2="32" y2="54"/><line x1="18" y1="46" x2="46" y2="46"/></svg>',
     "Red &rarr; <b>BLUE</b> &middot; Yel &rarr; <b>YEL</b> &middot; Blu &rarr; <b>RED</b>",
     "Red &rarr; <b>RED</b> &middot; Yel &rarr; <b>BLUE</b> &middot; Blu &rarr; <b>YEL</b>"),
    ("HOURGLASS", "Two mirrored triangles + side ticks",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round"><polygon points="12,12 52,12 12,52 52,52"/><line x1="6" y1="32" x2="20" y2="32"/><line x1="44" y1="32" x2="58" y2="32"/></svg>',
     "Red &rarr; <b>RED</b> &middot; Yel &rarr; <b>BLUE</b> &middot; Blu &rarr; <b>YEL</b>",
     "Red &rarr; <b>YEL</b> &middot; Yel &rarr; <b>RED</b> &middot; Blu &rarr; <b>BLUE</b>"),
    ("COIL", "Diamond enclosing zigzag wave",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round"><polygon points="32,8 56,32 32,56 8,32"/><polyline points="16,32 24,24 32,40 40,24 48,32"/></svg>',
     "Red &rarr; <b>YEL</b> &middot; Yel &rarr; <b>RED</b> &middot; Blu &rarr; <b>BLUE</b>",
     "Red &rarr; <b>BLUE</b> &middot; Yel &rarr; <b>RED</b> &middot; Blu &rarr; <b>YEL</b>"),
    ("ORBIT", "Slashed circle + two corner dots",
     '<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="#111" stroke-width="3.5" stroke-linecap="round"><circle cx="32" cy="32" r="18"/><line x1="9" y1="55" x2="55" y2="9"/><circle cx="13" cy="13" r="3.5" fill="#111"/><circle cx="51" cy="51" r="3.5" fill="#111"/></svg>',
     "Red &rarr; <b>RED</b> &middot; Yel &rarr; <b>YEL</b> &middot; Blu &rarr; <b>BLUE</b>",
     "Red &rarr; <b>BLUE</b> &middot; Yel &rarr; <b>RED</b> &middot; Blu &rarr; <b>YEL</b>"),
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
        "filename": "TM31_MANUAL_EASY",
        "subtitle": "MK2–MK5 Training Ordnance Series &middot; Field Training Edition",
        "stamp_cls": "stamp-easy",
        "stamp_txt": "TRAINING EDITION<br/>EASY",
        "header_tag": "TM-31 // TRAINING EDITION (EASY)",
        "clock": "07:00",
        "max_faults": "5",
        "fault_note": "5th fault detonates the device.",
        "nitro_speed": "&lt; 70°/s",
        "patch_errata": False,
        "simon_rounds": 3,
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
    },
    {
        "key": "NORMAL",
        "filename": "TM31_MANUAL_NORMAL",
        "subtitle": "MK2–MK5 Modular Ordnance Series &middot; Standard Operational Edition",
        "stamp_cls": "stamp-normal",
        "stamp_txt": "OPERATIONAL<br/>NORMAL",
        "header_tag": "TM-31 // OPERATIONAL EDITION (NORMAL)",
        "clock": "05:00",
        "max_faults": "5",
        "fault_note": "5th fault detonates the device.",
        "nitro_speed": "&lt; 45°/s",
        "patch_errata": True,
        "simon_rounds": 4,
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
    },
    {
        "key": "HARD",
        "filename": "TM31_MANUAL_HARD",
        "subtitle": "MK2–MK5 High-Threat Ordnance Series &middot; Spec-Ops Edition",
        "stamp_cls": "stamp-hard",
        "stamp_txt": "HIGH-THREAT<br/>HARD",
        "header_tag": "TM-31 // HIGH-THREAT EDITION (HARD)",
        "clock": "04:00",
        "max_faults": "3",
        "fault_note": "3rd fault detonates the device!",
        "nitro_speed": "&lt; 35°/s",
        "patch_errata": True,
        "simon_rounds": 5,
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
    },
]


def render_patch_section(ed):
    if not ed["patch_errata"]:
        errata1 = ""
        action_col_th = ""
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><code>0xA6 – 0xB6</code></td><td><code>0xA1 – 0xB1</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><code>0xA1 – 0xA5</code></td><td><code>0xA2 – 0xA6</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><code>0xB2 – 0xB5</code></td><td><code>0xB1 – 0xB6</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><code>0xA5 – 0xB1</code></td><td><code>0xA4 – 0xB6</code></td></tr>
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
    <i>Example:</i> <code>MK2</code> &rarr; <code>0xA3–0xB3</code> &middot; <code>MK3</code> &rarr; <code>0xA4–0xB4</code> &middot; <code>MK4</code> &rarr; <code>0xA5–0xB5</code> &middot; <code>MK5</code> &rarr; <code>0xA6–0xB6</code>.
  </div>
        """
        action_col_th = "<th>Probe Lead Action</th>"
        rows = f"""
      <tr><td class="left"><b><code>48V SPIKE</code></b></td><td>{WAVE_SPIKE}</td><td><b>LEAVE</b> seated</td><td><code>0xA6 – 0xB6</code></td><td><code>0xA1 – 0xB1</code></td></tr>
      <tr><td class="left"><b><code>FLATLINE</code></b></td><td>{WAVE_FLAT}</td><td><b>PULL FIRST</b></td><td><code>0xA1 – 0xA5</code></td><td><code>0xA2 – 0xA6</code></td></tr>
      <tr><td class="left"><b><code>SQUARE SYNC</code></b></td><td>{WAVE_SQ}</td><td><b>LEAVE</b> seated</td><td><code>0xB2 – 0xB5</code></td><td><code>0xB1 – 0xB6</code></td></tr>
      <tr><td class="left"><b><code>PHASE DRIFT</code></b></td><td>{WAVE_DRIFT}</td><td><b>PULL FIRST</b></td><td><code>0xA5 – 0xB1</code></td><td><code>0xA4 – 0xB6</code></td></tr>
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
  <h2>Diagnostic Bus &amp; Jumper Shunts (0xA / 0xB)</h2>
  <p><i>Applies when the Diagnostic Monitor displays a live oscilloscope grid (<code>AWAITING PROBE</code>).</i> The <code>0xA</code>/<code>0xB</code> jumper bus begins <b>empty</b>. First bridge the <b>Probe Lead</b> to trigger a live diagnostic reading, then complete the circuit with the <b>Shunt Lead</b>.</p>

  <h3>Initial Probe Lead</h3>
  <table>
    <thead><tr><th>Underside Data Plate Model</th><th><code>MK2</code></th><th><code>MK3</code></th><th><code>MK4</code></th><th><code>MK5</code></th></tr></thead>
    <tbody>
      <tr><td><b>Probe Lead Bridge</b></td><td><code>0xA1 – 0xB1</code></td><td><code>0xA2 – 0xB2</code></td><td><code>0xA3 – 0xB3</code></td><td><code>0xA4 – 0xB4</code></td></tr>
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
    if not ed["simon_invert"]:
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a steady cyan schematic emblem.</i> "
            f"The three illuminated phase keys (<b>Red</b>, <b>Yellow</b>, <b>Blue</b>) flash a growing sequence across <b>{ed['simon_rounds']} rounds</b>. "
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
            f'<tr><td>{svg}</td><td class="left"><b>{name}</b><br/><span style="font-size:8pt;color:#444">{desc}</span></td><td>{norm}</td></tr>'
            for name, desc, svg, norm, _ in GLYPHS
        )
    else:
        odd_txt = "1, 3" if ed["max_faults"] == "5" else "1"
        even_txt = "0, 2, 4" if ed["max_faults"] == "5" else "0, 2"
        intro = (
            f"<i>Applies when the Diagnostic Monitor displays a steady cyan schematic emblem and a phase status.</i> "
            f"The three illuminated phase keys (<b>Red</b>, <b>Yellow</b>, <b>Blue</b>) flash a growing sequence across <b>{ed['simon_rounds']} rounds</b>. "
            f"Use <code>PHASE: NORMAL</code> when the Fault Bar shows an <b>even</b> count ({even_txt}), or <code>PHASE: INVERTED</code> on an <b>odd</b> count ({odd_txt}):"
        )
        thead = f"""
      <tr>
        <th style="width:58px">Emblem</th>
        <th class="left" style="width:155px">Identifier &amp; Description</th>
        <th><code>PHASE: NORMAL</code><br/>(Even Faults: {even_txt})</th>
        <th><code>PHASE: INVERTED</code><br/>(Odd Faults: {odd_txt})</th>
      </tr>
        """
        rows = "\n".join(
            f'<tr><td>{svg}</td><td class="left"><b>{name}</b><br/><span style="font-size:8pt;color:#444">{desc}</span></td><td>{norm}</td><td>{inv}</td></tr>'
            for name, desc, svg, norm, inv in GLYPHS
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
        body = """
  <table>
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
    <ol style="font-size:9.4pt;line-height:1.45">
      <li>If <b>WORD == COLOR</b> <i>(matching trap, e.g., <code>GREEN</code> displayed in GREEN)</i> &rarr; Press <b>Slot 4</b>.</li>
      <li>Else if <b>WORD</b> is <b><code>RED</code></b> &rarr; If <b>COLOR</b> is <b><code>YELLOW</code></b>, press <b>Slot 1</b>; otherwise press the key inside the box matching the <b>COLOR</b>.</li>
      <li>Else if <b>COLOR</b> is <b><code>BLUE</code></b> &rarr; Press <b>Slot 3</b>.</li>
      <li>Else if <b>COLOR</b> is <b><code>GREEN</code></b> &rarr; Press the key inside the box matching the <b>WORD</b>.</li>
      <li>Otherwise &rarr; Press <b>Slot 2</b>.</li>
    </ol>
  </div>
  {errata}
"""


def build_html(ed):
    return f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<title>TM-31 Ordnance Neutralization Manual — {ed['key']}</title>
<style>{CSS}</style>
</head>
<body>

<!-- PAGE 1 -->
<section class="page">
  <div class="doc-header">
    <div class="title-block">
      <h1>TM-31 // ORDNANCE NEUTRALIZATION MANUAL</h1>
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
    <span>PAGE 1 OF 3</span>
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
    <span>PAGE 2 OF 3</span>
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
    <span>PAGE 3 OF 3</span>
  </div>
</section>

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
