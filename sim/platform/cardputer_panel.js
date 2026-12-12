// ============================================================================
// sim/platform/cardputer_panel.js — Simulated Cardputer Adv (TM-31 Field Manual)
// Renders the authentic TM-31 Expert Manual (with SVG Simon glyphs & Errata)
// plus the live GM Debug Cheat Sheet.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function renderExpertManualHtml() {
    const colNames = ['R', 'Y', 'B'];
    const glyphRows = BombSim.SIMON_GLYPHS.map(g => {
      const ev = g.even.map(c => colNames[c]).join(' / ');
      const od = g.odd.map(c => colNames[c]).join(' / ');
      return `<tr>
        <td>${BombSim.simonGlyphSvg(g.id)}</td>
        <td style="text-align:left"><b>${g.code}</b><br/><span style="color:#8b949e;font-size:10px">${g.desc}</span></td>
        <td><code>${ev}</code></td>
        <td><code>${od}</code></td>
      </tr>`;
    }).join('');

    const morseRows = BombSim.MORSE_TABLE.map(
      m => `<tr><td><b>${m.word}</b></td><td><code>${m.reply}</code> (${BombSim.MORSE_ALPHA[m.reply[0]]} / ${BombSim.MORSE_ALPHA[m.reply[1]]})</td><td>${m.pinDigit}</td></tr>`
    ).join('');

    return `
      <div class="manual-section">
        <h4>Handling — Nitroglycerine Guard &amp; 5-Strike Bar</h4>
        <p>Flip or tilt the device <b>slowly</b> (&lt; 45°/s, &ge; 50°—up to 180° is safe!) to inspect the bottom-corner OLED (<code>MK#-##</code> + <code>SER/PAR/USB/NET</code>). The <b>10-LED bar</b> tracks nitro agitation; the <b>5-LED hazard bar</b> counts strikes (5th strike detonates).</p>
      </div>

      <div class="manual-section">
        <h4>Stage 1 — Bus Patching (<code>0xA</code> / <code>0xB</code>, Starts Empty)</h4>
        <div class="errata-box">
          <b>FACTORY ERRATA — CHECK BEFORE PATCHING:</b><br/>
          &bull; <b>Errata 3.1:</b> If <b>Lot &ge; 50</b> AND <b>USB-</b>, swap rows <code>0xA &harr; 0xB</code> on <b>Step 2 only</b>.<br/>
          &bull; <b>Errata 7.4:</b> If <b>NET+</b>, header is mirrored—flip ALL column numbers (<code>1&harr;6, 2&harr;5, 3&harr;4</code>) on <b>every step</b>!
        </div>
        <p><b>Step 1 — Power Bus Shunt (Install FIRST, Cols 1–3):</b></p>
        <table class="mini-table">
          <thead><tr><th>Series</th><th>SER+</th><th>SER-</th></tr></thead>
          <tbody>
            <tr><td><b>MK2</b></td><td><code>0xA1–0xA3</code></td><td><code>0xA1–0xB2</code></td></tr>
            <tr><td><b>MK3</b></td><td><code>0xA2–0xB3</code></td><td><code>0xB1–0xB3</code></td></tr>
            <tr><td><b>MK4</b></td><td><code>0xA2–0xA3</code></td><td><code>0xA3–0xB1</code></td></tr>
            <tr><td><b>MK5</b></td><td><code>0xB1–0xB2</code></td><td><code>0xA2–0xB1</code></td></tr>
          </tbody>
        </table>
        <p style="margin-top:6px"><b>Step 2 — Logic Interlock Bypass (Install SECOND, Cols 4–6):</b></p>
        <table class="mini-table">
          <thead><tr><th>PAR / USB</th><th>Bypass Bridge</th></tr></thead>
          <tbody>
            <tr><td><code>PAR+ / USB+</code></td><td><code>0xA4–0xA6</code></td></tr>
            <tr><td><code>PAR+ / USB-</code></td><td><code>0xA4–0xB5</code></td></tr>
            <tr><td><code>PAR- / USB+</code></td><td><code>0xA5–0xB6</code></td></tr>
            <tr><td><code>PAR- / USB-</code></td><td><code>0xB4–0xB6</code></td></tr>
          </tbody>
        </table>
        <p style="margin-top:6px"><b>Step 3 — 48V Capacitor Discharge (ONLY if CoreS3 reads <code>BUS: 48V</code>):</b><br/>
        Bridge the <b>lowest unoccupied <code>0xA</code> pin in Cols 1–3</b> to the <b>highest unoccupied <code>0xB</code> pin in Cols 4–6</b> (apply Errata 7.4 mirroring last if <code>NET+</code>).</p>
      </div>

      <div class="manual-section">
        <h4>Stage 2 — Glyph Cipher (Simon R / Y / B)</h4>
        <p>Match the CoreS3 CRT glyph. Press column for <b>R / Y / B</b> flash by Even (0,2,4) vs Odd (1,3) strikes:</p>
        <table class="mini-table">
          <thead><tr><th>Glyph</th><th>Name</th><th>Even (R/Y/B)</th><th>Odd (R/Y/B)</th></tr></thead>
          <tbody>${glyphRows}</tbody>
        </table>
      </div>

      <div class="manual-section">
        <h4>Stage 3 — Acoustic Safe Cracker (0–23 Ring)</h4>
        <p>Using Model Series <code>S</code> (2–5) and Lot digits <code>L1, L2</code>, turn &amp; hold 0.85s:</p>
        <ul>
          <li><b>CW</b> to <code>(L1×2 + S) mod 24</code></li>
          <li><b>CCW</b> to <code>(L2×2 + [11 if SER+ else 5]) mod 24</code> <i>(+6 if equal)</i></li>
          <li><b>CW</b> to <code>((L1+L2)×2 + [15 if PAR+ else 3]) mod 24</code> <i>(+6 if equal)</i></li>
        </ul>
      </div>

      <div class="manual-section">
        <h4>Stage 4 — Morse RF Handshake</h4>
        <table class="mini-table">
          <thead><tr><th>Beacon Word</th><th>Tap TX Reply</th><th>PIN #4</th></tr></thead>
          <tbody>${morseRows}</tbody>
        </table>
      </div>

      <div class="manual-section">
        <h4>Stage 5 — Final Override PIN (+ <code>#</code>)</h4>
        <ol>
          <li>Model Series digit (<code>2–5</code>)</li>
          <li>Second digit of Lot (<code>0–9</code>)</li>
          <li>Count of enabled (<code>+</code>) features on bottom OLED (<code>0–4</code>)</li>
          <li>Morse table <b>PIN #4</b> digit</li>
        </ol>
      </div>
    `;
  }

  function renderCheatSheetHtml(engine) {
    const cfg = engine.config;
    const Stage = BombSim.StageId;
    const stageNames = ['1: PATCH', '2: SIMON', '3: SAFE', '4: MORSE', '5: KEYPAD'];
    const colNames = ['RED', 'YEL', 'BLU'];
    const glyph = BombSim.SIMON_GLYPHS[cfg.simonGlyphId];

    const featStr = cfg.features.map(f => `${f.name}${f.on ? '+' : '-'}`).join(' ');
    const patchList = cfg.patchSteps.map((s, idx) => {
      const done = engine.patch.stepIdx > idx ? ' ✅' : (engine.stage === Stage.PATCH && engine.patch.stepIdx === idx ? ' ◀' : '');
      return `${idx + 1}. ${s.label}: <code>${BombSim.pinName(s.fromPin)}↔${BombSim.pinName(s.toPin)}</code>${done}`;
    }).join('<br/>');

    const simonFlash = cfg.simonSequence.map(c => colNames[c]).join(' → ');
    const simonPress = cfg.simonSequence
      .map(c => colNames[BombSim.translateSimonColor(c, cfg.simonGlyphId, engine.strikes)])
      .join(' → ');
    const reply = cfg.morseEntry.reply;
    const replyDots = reply.split('').map(ch => `${ch}(${BombSim.MORSE_ALPHA[ch]})`).join('  ');

    return `
      <div class="cheat-grid">
        <div><b>Active Stage:</b> <code>${stageNames[engine.stage]}</code> · <b>Strikes:</b> <code>${engine.strikes}/5</code></div>
        <div><b>Seed:</b> <code>0x${cfg.seed.toString(16).toUpperCase().padStart(8, '0')}</code></div>
        <div><b>Bottom OLED:</b> <code>${cfg.modelLot}</code> · <code>${featStr}</code></div>
        <div><b>Bus / Errata:</b> <code>${cfg.busVoltage}V</code> · E3.1(RowSwap):<b>${cfg.errata31RowSwap ? 'YES' : 'no'}</b> · E7.4(Mirror):<b>${cfg.errata74Mirror ? 'YES' : 'no'}</b></div>
        <hr/>
        <div><b>Stage 1 Patch (in order):</b><br/>${patchList}</div>
        <div><b>Stage 2 Simon Glyph:</b> <code>${glyph.code}</code> (${engine.strikes % 2 === 0 ? 'EVEN' : 'ODD'} strikes)<br/>
          Flash: <code>${simonFlash}</code><br/>
          Press: <code>${simonPress}</code> ${engine.simon.solved ? '✅' : ''}
        </div>
        <div><b>Stage 3 Safe:</b> <code>CW ${cfg.safeTargets[0]} → CCW ${cfg.safeTargets[1]} → CW ${cfg.safeTargets[2]}</code> ${engine.safe.solved ? '✅' : `(pos ${engine.safe.pos})`}</div>
        <div><b>Stage 4 Morse:</b> <code>${cfg.morseEntry.word}</code> &rarr; Tap <code>${replyDots}</code> ${engine.morse.solved ? '✅' : ''}</div>
        <div><b>Stage 5 PIN:</b> <code>${cfg.finalPin}#</code> ${engine.keypad.solved ? '✅' : ''}</div>
      </div>
    `;
  }

  BombSim.renderExpertManualHtml = renderExpertManualHtml;
  BombSim.renderCheatSheetHtml = renderCheatSheetHtml;
})(window);
