// ============================================================================
// sim/core/puzzle_keypad.js — Stage 5: Final Override PIN Auth (12-Key Pad)
// Active only once Stages 1..4 have completed sequentially.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createKeypadState(config) {
    return {
      solved: false,
      targetPin: config.finalPin,
      entry: '',
    };
  }

  function updateKeypadPuzzle(st, inp, out, active) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;

    out.coreDisplay.keypadEntry = st.entry;

    if (!active || st.solved || !inp.keypadKeyPressed) {
      return { solvedNow: false, strike: false };
    }

    const key = inp.keypadKeyPressed;
    out.soundCue = Sfx.KEY_BEEP;
    out.hapticCue = Haptic.BUTTON_TAP;

    if (key === '*') {
      st.entry = '';
      out.coreDisplay.keypadEntry = '';
      return { solvedNow: false, strike: false };
    }

    if (key >= '0' && key <= '9') {
      if (st.entry.length < 4) {
        st.entry += key;
      }
      out.coreDisplay.keypadEntry = st.entry;
      return { solvedNow: false, strike: false };
    }

    if (key === '#') {
      if (st.entry.length < 4) {
        return { solvedNow: false, strike: false };
      }
      if (st.entry === st.targetPin) {
        st.solved = true;
        out.eventLog.push(`STAGE 5 COMPLETE -> Override PIN ${st.targetPin} accepted.`);
        return { solvedNow: true, strike: false };
      } else {
        const bad = st.entry;
        st.entry = '';
        out.coreDisplay.keypadEntry = '';
        out.coreDisplay.faultText = 'AUTH DENIED';
        out.eventLog.push(`KEYPAD STRIKE! Wrong PIN "${bad}" (expected ${st.targetPin})`);
        return { solvedNow: false, strike: true };
      }
    }

    return { solvedNow: false, strike: false };
  }

  BombSim.createKeypadState = createKeypadState;
  BombSim.updateKeypadPuzzle = updateKeypadPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
