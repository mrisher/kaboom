// ============================================================================
// sim/core/puzzle_keypad.js — Stage 5: KTaNE "Memory" on the 12-Key Keypad
// CoreS3 displays a big Greek prompt (α, β, γ, δ) above 4 shuffled keypad keys
// (Slots 1..4). Same 4 keys appear every round, so every earlier KEY is
// guaranteed to be on screen! Any strike resets Memory back to Round 1.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Computes expected { posIndex (0..3), label } for round r (0..4) given history.
   * promptIdx: 0=α, 1=β, 2=γ, 3=δ
   */
  function computeMemoryExpected(roundIdx, promptIdx, labels, history) {
    const byKey = key => {
      const idx = labels.indexOf(key);
      if (idx < 0) throw new Error(`Memory invariant violated: key '${key}' missing from [${labels.join(',')}]`);
      return { posIndex: idx, label: key };
    };
    const bySlot = slot0 => ({ posIndex: slot0, label: labels[slot0] });

    switch (roundIdx) {
      case 0: // Round 1
        if (promptIdx === 0 || promptIdx === 1) return bySlot(1); // α / β -> 2nd slot
        if (promptIdx === 2) return bySlot(2);                    // γ -> 3rd slot
        return bySlot(3);                                         // δ -> 4th slot

      case 1: // Round 2
        if (promptIdx === 0) return byKey('4');                   // α -> Key '4'
        if (promptIdx === 1 || promptIdx === 3) return bySlot(history[0].posIndex); // β / δ -> Same SLOT as R1
        return bySlot(0);                                         // γ -> 1st slot

      case 2: // Round 3
        if (promptIdx === 0) return byKey(history[1].label);      // α -> Same KEY as R2
        if (promptIdx === 1) return byKey(history[0].label);      // β -> Same KEY as R1
        if (promptIdx === 2) return bySlot(2);                    // γ -> 3rd slot
        return byKey('4');                                        // δ -> Key '4'

      case 3: // Round 4
        if (promptIdx === 0) return bySlot(history[0].posIndex);  // α -> Same SLOT as R1
        if (promptIdx === 1) return bySlot(0);                    // β -> 1st slot
        return bySlot(history[1].posIndex);                       // γ / δ -> Same SLOT as R2

      case 4: // Round 5 (Hard mode)
      default:
        if (promptIdx === 0) return byKey(history[0].label);      // α -> Same KEY as R1
        if (promptIdx === 1) return byKey(history[1].label);      // β -> Same KEY as R2
        if (promptIdx === 2) return byKey(history[3].label);      // γ -> Same KEY as R4
        return byKey(history[2].label);                           // δ -> Same KEY as R3
    }
  }

  function createKeypadState(config) {
    return {
      solved: false,
      rounds: config.memoryRounds.map(r => ({
        promptIdx: r.promptIdx,
        promptSymbol: r.promptSymbol,
        labels: r.labels.slice(),
      })),
      roundIdx: 0,
      history: [],
    };
  }

  function updateKeypadPuzzle(st, inp, out, active) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;

    const cur = st.rounds[Math.min(st.roundIdx, st.rounds.length - 1)];
    out.coreDisplay.memoryPromptSymbol = cur.promptSymbol;
    out.coreDisplay.memoryLabels = cur.labels;
    out.coreDisplay.memoryRound = st.roundIdx;
    out.coreDisplay.memoryTotalRounds = st.rounds.length;

    if (!active || st.solved || !inp.keypadKeyPressed) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    const key = inp.keypadKeyPressed;
    out.soundCue = Sfx.KEY_BEEP;
    out.hapticCue = Haptic.BUTTON_TAP;

    const expected = computeMemoryExpected(st.roundIdx, cur.promptIdx, cur.labels, st.history);

    if (key === expected.label) {
      st.history.push(expected);
      st.roundIdx++;
      out.eventLog.push(`Memory R${st.roundIdx}/${st.rounds.length} OK: key "${key}" (slot ${expected.posIndex + 1})`);

      if (st.roundIdx >= st.rounds.length) {
        st.solved = true;
        out.eventLog.push('STAGE 5 COMPLETE -> Memory override cleared!');
        return { solvedNow: true, strike: false, softRelay: false };
      }
      return { solvedNow: false, strike: false, softRelay: true };
    } else {
      out.coreDisplay.faultText = 'MEMORY RESET';
      out.eventLog.push(`MEMORY STRIKE! Pressed "${key}", expected key "${expected.label}" (slot ${expected.posIndex + 1}) -> reset to R1`);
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
