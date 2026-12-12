// ============================================================================
// sim/core/puzzle_keypad.js — Stage 5: KTaNE "Memory" on the 12-Key Keypad
// CoreS3 displays a big prompt digit (1..4) above 4 shuffled key labels
// (Positions 1..4). Player presses the matching physical key on the 12-key pad!
// Any strike resets Memory cleanly back to Round 1.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Computes expected { posIndex (0..3), label } for round r (0..4) given history.
   */
  function computeMemoryExpected(roundIdx, promptDigit, labels, history) {
    // Helper: find position of a given label in current labels array
    const byLabel = lbl => {
      const idx = labels.indexOf(lbl);
      return idx >= 0 ? { posIndex: idx, label: lbl } : { posIndex: 0, label: labels[0] };
    };
    const byPos = pos0 => ({ posIndex: pos0, label: labels[pos0] });

    switch (roundIdx) {
      case 0: // Round 1
        if (promptDigit === 1 || promptDigit === 2) return byPos(1); // Position 2
        if (promptDigit === 3) return byPos(2);                      // Position 3
        return byPos(3);                                             // Position 4

      case 1: // Round 2
        if (promptDigit === 1) return byLabel('4');                  // Key labeled '4'
        if (promptDigit === 2 || promptDigit === 4) return byPos(history[0].posIndex); // Same POSITION as Round 1
        return byPos(0);                                             // Position 1

      case 2: // Round 3
        if (promptDigit === 1) return byLabel(history[1].label);     // Same LABEL as Round 2
        if (promptDigit === 2) return byLabel(history[0].label);     // Same LABEL as Round 1
        if (promptDigit === 3) return byPos(2);                      // Position 3
        return byLabel('4');                                         // Key labeled '4'

      case 3: // Round 4
        if (promptDigit === 1) return byPos(history[0].posIndex);    // Same POSITION as Round 1
        if (promptDigit === 2) return byPos(0);                      // Position 1
        return byPos(history[1].posIndex);                           // Same POSITION as Round 2

      case 4: // Round 5 (Hard mode)
      default:
        if (promptDigit === 1) return byLabel(history[0].label);     // Same LABEL as Round 1
        if (promptDigit === 2) return byLabel(history[1].label);     // Same LABEL as Round 2
        if (promptDigit === 3) return byLabel(history[3].label);     // Same LABEL as Round 4
        return byLabel(history[2].label);                            // Same LABEL as Round 3
    }
  }

  function createKeypadState(config) {
    return {
      solved: false,
      rounds: config.memoryRounds.map(r => ({ promptDigit: r.promptDigit, labels: r.labels.slice() })),
      roundIdx: 0,
      history: [], // [{ posIndex, label }]
    };
  }

  function updateKeypadPuzzle(st, inp, out, active) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;

    const cur = st.rounds[Math.min(st.roundIdx, st.rounds.length - 1)];
    out.coreDisplay.memoryPromptDigit = cur.promptDigit;
    out.coreDisplay.memoryLabels = cur.labels;
    out.coreDisplay.memoryRound = st.roundIdx;
    out.coreDisplay.memoryTotalRounds = st.rounds.length;

    if (!active || st.solved || !inp.keypadKeyPressed) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    const key = inp.keypadKeyPressed;
    out.soundCue = Sfx.KEY_BEEP;
    out.hapticCue = Haptic.BUTTON_TAP;

    const expected = computeMemoryExpected(st.roundIdx, cur.promptDigit, cur.labels, st.history);

    if (key === expected.label) {
      st.history.push(expected);
      st.roundIdx++;
      out.eventLog.push(`Memory R${st.roundIdx}/${st.rounds.length} OK: pressed "${key}" (pos ${expected.posIndex + 1})`);

      if (st.roundIdx >= st.rounds.length) {
        st.solved = true;
        out.eventLog.push('STAGE 5 COMPLETE -> Memory override cleared!');
        return { solvedNow: true, strike: false, softRelay: false };
      }
      return { solvedNow: false, strike: false, softRelay: true };
    } else {
      // Strike! Reset Memory back to Round 1
      out.coreDisplay.faultText = 'MEMORY RESET';
      out.eventLog.push(`MEMORY STRIKE! Pressed "${key}", expected "${expected.label}" (pos ${expected.posIndex + 1}) -> reset to R1`);
      st.roundIdx = 0;
      st.history.length = 0;
      return { solvedNow: false, strike: true, softRelay: false };
    }
  }

  BombSim.computeMemoryExpected = computeMemoryExpected;
  BombSim.createKeypadState = createKeypadState;
  BombSim.updateKeypadPuzzle = updateKeypadPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
