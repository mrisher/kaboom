// ============================================================================
// sim/platform/cardputer_panel.js — Simulated M5Stack Cardputer Adv Companion
// Renders the Expert Defusal Manual AND optional GM Cheat Sheet / Serial Log.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function renderExpertManualHtml() {
    const morseRows = BombSim.MORSE_TABLE.map(
      m => `<tr><td><b>${m.word}</b></td><td><code>${m.reply}</code> (${BombSim.MORSE_ALPHA[m.reply[0]]} / ${BombSim.MORSE_ALPHA[m.reply[1]]})</td><td>${m.pinDigit}</td></tr>`
    ).join('');

    return `
      <div class="manual-section">
        <h4>1. Bottom Serial &amp; Nitroglycerine Guard</h4>
        <p>Flip or tilt the bomb <b>slowly</b> (&lt; 45°/s, &ge; 50° angle—even 180° upside-down is safe!) to inspect the bottom-corner OLED. The <b>10-LED bar</b> tracks nitroglycerine agitation (speed/jerk only); the <b>5-LED bar</b> lights up green as each of the 5 modules is disarmed.</p>
      </div>
      <div class="manual-section">
        <h4>2. Patchboard (FH206 2×6)</h4>
        <ol>
          <li>If <b>PAR</b> port present &amp; last serial digit <b>ODD</b>: <b>Pull RED</b> wire.</li>
          <li>Else if serial has a <b>VOWEL (A/E/U)</b>: Move <b>BLUE</b> wire to <b>A5 &harr; B6</b>.</li>
          <li>Else if <b>SER</b> port present: <b>Pull YELLOW</b> wire.</li>
          <li>Otherwise: Move <b>GREEN</b> wire to <b>A6 &harr; B5</b>.</li>
        </ol>
      </div>
      <div class="manual-section">
        <h4>3. Simon (Red / Yellow / Blue)</h4>
        <p>Translate each flashing button by <b>Serial Vowel</b> &amp; <b>Strikes</b>:</p>
        <table class="mini-table">
          <thead><tr><th>Has Vowel</th><th>Strikes</th><th>R&rarr;</th><th>Y&rarr;</th><th>B&rarr;</th></tr></thead>
          <tbody>
            <tr><td>Yes</td><td>0</td><td>B</td><td>R</td><td>Y</td></tr>
            <tr><td>Yes</td><td>1</td><td>Y</td><td>B</td><td>R</td></tr>
            <tr><td>Yes</td><td>2</td><td>R</td><td>B</td><td>Y</td></tr>
            <tr><td>No</td><td>0</td><td>Y</td><td>B</td><td>R</td></tr>
            <tr><td>No</td><td>1</td><td>B</td><td>Y</td><td>R</td></tr>
            <tr><td>No</td><td>2</td><td>Y</td><td>R</td><td>B</td></tr>
          </tbody>
        </table>
      </div>
      <div class="manual-section">
        <h4>4. Safe Cracker (0–23 Ring)</h4>
        <p>Using serial digits <code>d0, d1, d2</code> (the 3 digits after the hyphen), hold 0.85s on each target:</p>
        <ul>
          <li><b>CW</b> to <code>(d0×2 + 3) mod 24</code></li>
          <li><b>CCW</b> to <code>(d1×2 + 9) mod 24</code> <i>(+6 if same as #1)</i></li>
          <li><b>CW</b> to <code>(d2×2 + [6 if vowel else 15]) mod 24</code> <i>(+6 if same as #2)</i></li>
        </ul>
      </div>
      <div class="manual-section">
        <h4>5. Morse Beacon &amp; TX Reply</h4>
        <table class="mini-table">
          <thead><tr><th>Beacon Word</th><th>Tap TX Reply</th><th>PIN #4</th></tr></thead>
          <tbody>${morseRows}</tbody>
        </table>
      </div>
      <div class="manual-section">
        <h4>6. Final 4-Digit Keypad PIN (+ <code>#</code>)</h4>
        <p>Solve the 4 modules above first, then enter:</p>
        <ol>
          <li>First digit in serial (before hyphen)</li>
          <li>Last digit in serial</li>
          <li>Total count of ports on bottom plate (1–4)</li>
          <li>Morse table <b>PIN #4</b> digit</li>
        </ol>
      </div>
    `;
  }

  function renderCheatSheetHtml(engine) {
    const cfg = engine.config;
    const colNames = ['RED', 'YEL', 'BLU'];
    const simonFlash = cfg.simonSequence.map(c => colNames[c]).join(' → ');
    const simonPress = cfg.simonSequence
      .map(c => colNames[BombSim.translateSimonColor(c, cfg.serialHasVowel, engine.strikes)])
      .join(' → ');
    const reply = cfg.morseEntry.reply;
    const replyDots = reply.split('').map(ch => `${ch}(${BombSim.MORSE_ALPHA[ch]})`).join('  ');

    return `
      <div class="cheat-grid">
        <div><b>Seed:</b> <code>0x${cfg.seed.toString(16).toUpperCase().padStart(8, '0')}</code></div>
        <div><b>Serial:</b> <code>${cfg.serial}</code> (${cfg.serialHasVowel ? 'VOWEL' : 'no vowel'}, ${cfg.lastDigitOdd ? 'ODD' : 'EVEN'})</div>
        <div><b>Ports (${cfg.portLabels.length}):</b> <code>${cfg.portLabels.join(', ')}</code></div>
        <hr/>
        <div><b>Patch:</b> ${cfg.patchRule.summary} ${engine.patch.solved ? '✅' : ''}</div>
        <div><b>Simon Flash:</b> <code>${simonFlash}</code></div>
        <div><b>Simon Press (${engine.strikes} strk):</b> <code>${simonPress}</code> ${engine.simon.solved ? '✅' : `(stage ${engine.simon.stage}/4)`}</div>
        <div><b>Safe Combo:</b> <code>CW ${cfg.safeTargets[0]} → CCW ${cfg.safeTargets[1]} → CW ${cfg.safeTargets[2]}</code> ${engine.safe.solved ? '✅' : `(pos ${engine.safe.pos})`}</div>
        <div><b>Morse:</b> Beacon <code>${cfg.morseEntry.word}</code> &rarr; Tap <code>${replyDots}</code> ${engine.morse.solved ? '✅' : ''}</div>
        <div><b>Final PIN:</b> <code>${cfg.finalPin}#</code> ${engine.keypad.solved ? '✅' : ''}</div>
      </div>
    `;
  }

  BombSim.renderExpertManualHtml = renderExpertManualHtml;
  BombSim.renderCheatSheetHtml = renderCheatSheetHtml;
})(window);
