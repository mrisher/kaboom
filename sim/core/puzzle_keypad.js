// ============================================================================
// sim/core/puzzle_keypad.js — Stage 5: Stroop Override Test (12-Key Keypad)
// CoreS3 displays a color WORD in a clashing INK color above 4 color-tinted
// keypad slots (Slots 1..4). Expert rules mix Slot numbers & Color-Box keys!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Computes expected { slotIdx (0..3), key, reason } for a Stroop round.
   * Color IDs: 0=RED, 1=BLUE, 2=GREEN, 3=YELLOW.
   */
  function computeStroopExpected(round, parOn, parMirrorsSlots) {
    const W = round.wordColorId;
    const I = round.inkColorId;
    const boxes = round.boxes;

    const byBoxColor = (cid, reason) => {
      const idx = boxes.findIndex(b => b.colorId === cid);
      return { slotIdx: idx, key: boxes[idx].key, reason };
    };
    const bySlot = (slot0, reason) => {
      const actualSlot = (parMirrorsSlots && parOn) ? (3 - slot0) : slot0;
      const suffix = (parMirrorsSlots && parOn) ? ' (PAR+ mirrored)' : '';
      return { slotIdx: actualSlot, key: boxes[actualSlot].key, reason: reason + suffix };
    };

    // 1. Matching Word & Color trap (e.g. GREEN in GREEN) -> Slot 4
    if (W === I) {
      return bySlot(3, 'Word == Color -> Slot 4');
    }
    // 2. Word is RED -> box matching COLOR (unless COLOR is YELLOW -> Slot 1)
    if (W === 0) {
      if (I === 3) return bySlot(0, 'Word=RED & Color=YELLOW -> Slot 1');
      return byBoxColor(I, `Word=RED -> ${BombSim.STROOP_COLORS[I].name} box`);
    }
    // 3. Color is BLUE -> Slot 3
    if (I === 1) {
      return bySlot(2, 'Color=BLUE -> Slot 3');
    }
    // 4. Color is GREEN -> box matching the WORD
    if (I === 2) {
      return byBoxColor(W, `Color=GREEN -> ${BombSim.STROOP_COLORS[W].name} box`);
    }
    // 5. Otherwise -> Slot 2
    return bySlot(1, 'Default -> Slot 2');
  }

  function createKeypadState(config) {
    return {
      solved: false,
      rounds: config.stroopRounds.map(r => ({
        wordColorId: r.wordColorId,
        wordText: r.wordText,
        inkColorId: r.inkColorId,
        boxes: r.boxes.map(b => ({ ...b })),
      })),
      parOn: config.parOn,
      parMirrorsSlots: config.difficulty.stroopParMirrorsSlots,
      resetOnStrike: config.difficulty.stroopResetOnStrike,
      roundIdx: 0,
    };
  }

  function updateKeypadPuzzle(st, inp, out, active) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;

    const cur = st.rounds[Math.min(st.roundIdx, st.rounds.length - 1)];
    out.coreDisplay.stroopWord = cur.wordText;
    out.coreDisplay.stroopInkId = cur.inkColorId;
    out.coreDisplay.stroopBoxes = cur.boxes;
    out.coreDisplay.stroopRound = st.roundIdx;
    out.coreDisplay.stroopTotalRounds = st.rounds.length;

    if (!active || st.solved || !inp.keypadKeyPressed) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    const key = inp.keypadKeyPressed;
    out.soundCue = Sfx.KEY_BEEP;
    out.hapticCue = Haptic.BUTTON_TAP;

    const exp = computeStroopExpected(cur, st.parOn, st.parMirrorsSlots);
    if (key === exp.key) {
      st.roundIdx++;
      out.eventLog.push(`Stroop R${st.roundIdx}/${st.rounds.length} OK: key "${key}" (${exp.reason})`);
      if (st.roundIdx >= st.rounds.length) {
        st.solved = true;
        out.eventLog.push('STAGE 5 COMPLETE -> Stroop override cleared!');
        return { solvedNow: true, strike: false, softRelay: false };
      }
      return { solvedNow: false, strike: false, softRelay: true };
    } else {
      out.coreDisplay.faultText = 'STROOP FAULT';
      out.eventLog.push(`STROOP STRIKE! Pressed "${key}", expected "${exp.key}" (${exp.reason})`);
      if (st.resetOnStrike) {
        st.roundIdx = 0;
      }
      return { solvedNow: false, strike: true, softRelay: false };
    }
  }

  BombSim.computeStroopExpected = computeStroopExpected;
  BombSim.createKeypadState = createKeypadState;
  BombSim.updateKeypadPuzzle = updateKeypadPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
