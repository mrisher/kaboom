// ============================================================================
// sim/platform/cardputer_panel.js — Difficulty-Aware TM-31 Field Manual
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function renderExpertManualHtml(diff) {
    const colNames = ['R', 'Y', 'B'];
    const fmtMap = arr => `R→<b>${colNames[arr[0]]}</b>, Y→<b>${colNames[arr[1]]}</b>, B→<b>${colNames[arr[2]]}</b>`;

    const glyphPool = BombSim.SIMON_GLYPHS.slice(0, diff.simonGlyphPool || 6);
    const glyphRows = glyphPool.map(g => `<tr>
      <td>${BombSim.simonGlyphSvg(g.id)}</td>
      <td style="text-align:left"><b>${g.code}</b></td>
      <td>${fmtMap(g.normal)}</td>
      ${diff.simonStrikeInversion ? `<td>${fmtMap(g.inverted)}</td>` : ''}
    </tr>`).join('');

    const safePool = diff.safeUseHomophones ? BombSim.SAFE_WORDS_HOMOPHONE : BombSim.SAFE_WORDS_EASY;
    const safeRows = safePool.map(w => {
      const dir = w.dir > 0 ? 'CW' : 'CCW';
      const action = w.mode === 'ABS' ? `${dir} <b>to ${w.val}</b>` : `${dir} <b>${w.val} clicks</b>`;
      return `<tr><td><b>${w.word}</b></td><td>${action}</td></tr>`;
    }).join('');

    const wordToMorse = w => w.split('').map(ch => BombSim.MORSE_ALPHA[ch] || '').join(' ').replace(/\./g, '·').replace(/-/g, '−');
    const morseRows = BombSim.MORSE_GRID_WORDS.map(m =>
      `<tr><td><code>${wordToMorse(m.word)}</code></td><td><b>${m.word}</b></td><td><code>${m.reply}</code></td><td><code>${m.pattern.replace(/\./g, '·').replace(/-/g, '−')}</code></td></tr>`
    ).join('');

    return `
      <div class="manual-section">
        <h4>Profile: <code>${diff.name}</code> (${Math.round(diff.initialTimeMs/60000)}m · ${diff.maxStrikes} strikes · &lt;${diff.imuSafeRateDegS}°/s nitro)</h4>
        <p>Flip/tilt the box <b>slowly</b> to inspect the bottom-corner OLED (<code>MK#-##</code> + <code>SER/PAR/USB/NET</code>).</p>
      </div>

      <div class="manual-section">
        <h4>Stage 1 — Live Multimeter Probing (<code>0xA</code> / <code>0xB</code>)</h4>
        <p><b>Step 1 — Plug Probe #1:</b> <code>MK2</code>→<code>0xA1–0xB1</code> · <code>MK3</code>→<code>0xA2–0xB2</code> · <code>MK4</code>→<code>0xA3–0xB3</code> · <code>MK5</code>→<code>0xA4–0xB4</code>.</p>
        ${diff.patchAllowErrata1 ? `<div class="errata-box"><b>Errata 1:</b> If <b>NET+</b> on bottom OLED, shift Probe #1 <b>+2 columns right</b> (e.g., MK4 → <code>0xA5–0xB5</code>).</div>` : ''}
        <p><b>Step 2 — Read Live CoreS3 Oscilloscope &amp; Shunt:</b></p>
        <table class="mini-table">
          <thead><tr><th>CoreS3 Reading</th><th>Probe #1</th><th>Shunt #2 (Fallback)</th></tr></thead>
          <tbody>
            <tr><td><b>48V SPIKE</b></td><td>${diff.patchAlwaysLeaveProbe ? 'LEAVE' : 'LEAVE'}</td><td><code>0xA6–0xB6</code> (<code>0xA1–0xB1</code>)</td></tr>
            <tr><td><b>FLATLINE</b></td><td>${diff.patchAlwaysLeaveProbe ? 'LEAVE' : '<b>PULL FIRST</b>'}</td><td><code>0xA1–0xA5</code> (<code>0xA2–0xA6</code>)</td></tr>
            <tr><td><b>SQUARE SYNC</b></td><td>${diff.patchAlwaysLeaveProbe ? 'LEAVE' : 'LEAVE'}</td><td><code>0xB2–0xB5</code> (<code>0xB1–0xB6</code>)</td></tr>
            <tr><td><b>PHASE DRIFT</b></td><td>${diff.patchAlwaysLeaveProbe ? 'LEAVE' : '<b>PULL FIRST</b>'}</td><td><code>0xA5–0xB1</code> (<code>0xA4–0xB6</code>)</td></tr>
          </tbody>
        </table>
        ${diff.patchAllowErrata2 ? `<div class="errata-box" style="margin-top:5px"><b>Errata 2:</b> If <b>SER+</b> on bottom OLED, <b>REVERSE</b> the Leave / Pull rule! Use Fallback pins if Probe #1 stays in and occupies a Shunt #2 pin.</div>` : ''}
      </div>

      <div class="manual-section">
        <h4>Stage 2 — 3-Phase Channel Handshake (Simon)</h4>
        <p>Match the CoreS3 schematic stamp (${diff.simonMaxStage} rounds). When a button flashes, press its remapped button:</p>
        <table class="mini-table">
          <thead><tr><th>Stamp</th><th>Name</th><th>PHASE: NORMAL</th>${diff.simonStrikeInversion ? '<th>PHASE: INVERTED</th>' : ''}</tr></thead>
          <tbody>${glyphRows}</tbody>
        </table>
      </div>

      <div class="manual-section">
        <h4>Stage 3 — Word Combination Lock (${diff.safeTumblers} stops)</h4>
        <p>Approach each target in the stated direction and hold ~0.8s (green bar fills). <b>Overshot?</b> Nudge back 1 click past the target and approach again—or keep spinning around. ${diff.safeAllowDeltas ? 'For <b>"N clicks"</b>, count from the <b>dim pulsing start LED</b> on the ring (return to it anytime to recount).' : 'All targets are absolute dial numbers.'} ${diff.safeNetReversesDir ? '<br/><span style="color:#fde68a"><b>HARD Errata:</b> If <b>NET+</b>, reverse CW ↔ CCW!</span>' : ''}</p>
        <table class="mini-table">
          <thead><tr><th>CoreS3 Word</th><th>Dial Instruction</th></tr></thead>
          <tbody>${safeRows}</tbody>
        </table>
      </div>

      <div class="manual-section">
        <h4>Stage 4 — RGB Morse &amp; 3×3 Grid</h4>
        <p>Long dark pause (~3s) separates each repetition of the 3 Morse letters. ${diff.morseUseColorOffset
          ? `Find the Morsed word in the CoreS3 3×3 grid, then shift 1 cell by <b>LED color</b> (no wrapping): <b>AMBER=UP</b>, <b>GREEN=DOWN</b>, <b>CYAN=LEFT</b>, <b>RED=RIGHT</b>. Tap that cell's Morse reply!`
          : (diff.morseShowRawDotsOnScreen
            ? 'Find the Morsed word on the CoreS3 3×3 grid and tap the dots/dashes shown right inside that cell!'
            : 'Find the Morsed word on the CoreS3 3×3 grid (or table below) and tap its 2-letter Morse reply!')}<br/>
        <i>TX key: quick tap = <b>DOT (·)</b> · short hold (&ge;${diff.morseTxDashMs}ms) = <b>DASH (−)</b> · pause briefly to submit.</i></p>
        <table class="mini-table">
          <thead><tr><th>Beacon Morse</th><th>Word</th><th>Code</th><th>Reply Tap</th></tr></thead>
          <tbody>${morseRows}</tbody>
        </table>
      </div>

      <div class="manual-section">
        <h4>Stage 5 — Stroop Override (${diff.stroopRounds} rounds on 12-Key Pad)</h4>
        <p>CoreS3 shows a <b>WORD</b> displayed in a <b>COLOR</b> above 4 color-framed key boxes (<b>Slots 1–4</b> left→right). First matching rule wins:</p>
        <ol>
          <li>If <b>WORD == COLOR</b> (same!) &rarr; press <b>Slot 4</b>.</li>
          <li>Else if <b>WORD</b> is <b>RED</b> &rarr; if <b>COLOR</b> is <b>YELLOW</b> press <b>Slot 1</b>; otherwise press the key in the box matching the <b>COLOR</b>.</li>
          <li>Else if <b>COLOR</b> is <b>BLUE</b> &rarr; press <b>Slot 3</b>.</li>
          <li>Else if <b>COLOR</b> is <b>GREEN</b> &rarr; press the key in the box matching the <b>WORD</b>.</li>
          <li>Otherwise &rarr; press <b>Slot 2</b>.</li>
        </ol>
        ${diff.stroopParMirrorsSlots ? `<div class="errata-box"><b>HARD Errata:</b> If <b>PAR+</b> on bottom OLED, mirror Slot numbers (<b>1↔4, 2↔3</b>). Strike resets to Round 1!</div>` : ''}
      </div>

      <div class="manual-section">
        <h4>Optional — Shortwave Numbers Station (3-Word NATO &rarr; 4-Digit Code)</h4>
        <p>Turn the <b>rotary dial</b> to scan shortwave frequencies until the tuning whistle locks onto a repeating <b>3-word NATO phrase</b>. Look up the 3-word phrase below and enter its 4-digit code on the keypad (<code>*</code> clears, <code>#</code> replays).${diff.voiceUsbReversesPin ? ' <span style="color:#fde68a"><b>HARD:</b> If <b>USB+</b>, enter the 4-digit code in <b>reverse order</b>!</span>' : ''}</p>
        <table class="mini-table">
          <thead><tr><th style="text-align:left">3-Word Spoken Phrase</th><th>Code</th></tr></thead>
          <tbody>
            ${BombSim.NATO_PHRASES.map(p => {
              const phrase = p.words.map(ch => BombSim.NATO_WORD_NAMES[ch]).join(' – ');
              return `<tr><td style="text-align:left">${phrase}</td><td><b><code>${p.code}</code></b></td></tr>`;
            }).join('')}
          </tbody>
        </table>
      </div>
    `;
  }

  function renderCheatSheetHtml(engine) {
    const cfg = engine.config;
    const diff = cfg.difficulty;
    const stageNames = ['1: PATCH', '2: SIMON', '3: SAFE', '4: MORSE', '5: STROOP', '6: VOICE PIN'];
    const colNames = ['RED', 'YEL', 'BLU'];
    const p = cfg.patch;
    const glyph = BombSim.SIMON_GLYPHS[cfg.simonGlyphId];
    const featStr = cfg.features.map(f => `${f.name}${f.on ? '+' : '-'}`).join(' ');

    const simonFlash = cfg.simonSequence.map(c => colNames[c]).join(' → ');
    const simonPress = cfg.simonSequence
      .map(c => colNames[BombSim.translateSimonColor(c, cfg.simonGlyphId, engine.strikes, diff.simonStrikeInversion)])
      .join(' → ');

    const safeDesc = cfg.safeSteps.map((s, i) => {
      const dir = s.dir > 0 ? 'CW' : 'CCW';
      const detail = s.mode === 'ABS' ? `${dir} to ${s.val}` : `${dir} +${s.val}`;
      const curTarget = (i === engine.safe.step) ? ` (target=${BombSim.currentSafeTargetPos(engine.safe)})` : '';
      return `${s.word}: <code>${detail}</code>${curTarget}`;
    }).join(' | ');

    // Compute live expected Stroop key for current round
    const stCur = engine.keypad.rounds[Math.min(engine.keypad.roundIdx, engine.keypad.rounds.length - 1)];
    const stExp = engine.keypad.solved
      ? null
      : BombSim.computeStroopExpected(stCur, cfg.parOn, diff.stroopParMirrorsSlots);
    const inkName = BombSim.STROOP_COLORS[stCur.inkColorId].name;

    return `
      <div class="cheat-grid">
        <div><b>Profile:</b> <code>${diff.name}</code> · <b>Stage:</b> <code>${stageNames[engine.stage]}</code> · <b>Strikes:</b> <code>${engine.strikes}/${diff.maxStrikes}</code></div>
        <div><b>Bottom OLED:</b> <code>${cfg.modelLot}</code> · <code>${featStr}</code></div>
        <hr/>
        <div><b>1. Patch Probe #1:</b> <code>${BombSim.pinName(p.probeBridge.fromPin)}↔${BombSim.pinName(p.probeBridge.toPin)}</code> ${p.errata1ProbeShift ? '(E1 +2)' : ''}<br/>
          Scope: <code>${p.readingCode}</code> → <b>${p.mustLeaveProbe ? 'LEAVE #1' : 'PULL #1 FIRST'}</b> ${p.errata2ReverseLeave ? '(E2 rev)' : ''}<br/>
          <b>Shunt #2:</b> <code>${BombSim.pinName(p.shuntBridge.fromPin)}↔${BombSim.pinName(p.shuntBridge.toPin)}</code> ${engine.patch.solved ? '✅' : ''}
        </div>
        <div><b>2. Simon:</b> <code>${glyph.code}</code> (${(diff.simonStrikeInversion && engine.strikes % 2 === 1) ? 'INVERTED' : 'NORMAL'})<br/>
          Flash: <code>${simonFlash}</code><br/>
          Press: <code>${simonPress}</code> ${engine.simon.solved ? '✅' : `(R${engine.simon.stage}/${diff.simonMaxStage})`}
        </div>
        <div><b>3. Safe:</b> ${safeDesc} ${engine.safe.solved ? '✅' : `(pos=${engine.safe.pos})`}</div>
        <div><b>4. Morse:</b> Beacon <code>${cfg.morse.beaconWord}</code> (${cfg.morse.beaconColor.name}, shift=${cfg.morse.shiftDist})<br/>
          Target cell: <b>${cfg.morse.targetWord}</b> → Tap <code>${cfg.morse.targetReply}</code> (<code>${cfg.morse.targetPattern}</code>) ${engine.morse.solved ? '✅' : ''}
        </div>
        <div><b>5. Stroop (R${engine.keypad.roundIdx + 1}/${engine.keypad.rounds.length}, "${stCur.wordText}" in ${inkName}):</b> ${!stExp ? '✅' : `Press <code>${stExp.key}</code> (Slot ${stExp.slotIdx + 1} — ${stExp.reason})`}</div>
        <div><b>6. Numbers Station (${cfg.voicePin.enabled ? 'ON' : 'OFF'}${cfg.voicePin.reversed ? ', USB+ REV' : ''}):</b>
          Tune to <code>#${cfg.voicePin.targetChan} (${(4.10 + cfg.voicePin.targetChan * 0.20).toFixed(2)} MHz)</code><br/>
          Phrase: <code>${cfg.voicePin.words.map(ch => BombSim.NATO_WORD_NAMES[ch]).join(' – ')}</code> &rarr; Code: <code>${cfg.voicePin.expectedPin}</code> ${engine.voicePin.solved ? '✅' : ''}
        </div>
      </div>
    `;
  }

  BombSim.renderExpertManualHtml = renderExpertManualHtml;
  BombSim.renderCheatSheetHtml = renderCheatSheetHtml;
})(window);
