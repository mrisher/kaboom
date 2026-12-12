// ============================================================================
// sim/core/puzzle_keypad.js — Step 6b: 12-Key Capacitive Touch Final PIN
// Enter the 4-digit disarm code. '*' clears, '#' submits (or auto-submits at 4
// digits if desired — here '#' submits OR auto-submits on 4th digit!).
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

  function updateKeypadPuzzle(st, inp, out, otherModulesSolved) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;

    out.coreScreen.keypadEntry = st.solved ? 'ARM OFF' : st.entry.padEnd(4, '_');

    if (st.solved || !inp.keypadKeyPressed) {
      return { solvedNow: false, strike: false };
    }

    const key = inp.keypadKeyPressed;
    out.soundCue = Sfx.KEY_BEEP;
    out.hapticCue = Haptic.BUTTON_TAP;

    if (key === '*') {
      st.entry = '';
      out.coreScreen.keypadEntry = '____';
      return { solvedNow: false, strike: false };
    }

    if (key >= '0' && key <= '9') {
      if (st.entry.length < 4) {
        st.entry += key;
      }
      out.coreScreen.keypadEntry = st.entry.padEnd(4, '_');
      return { solvedNow: false, strike: false };
    }

    if (key === '#') {
      if (st.entry.length < 4) {
        out.eventLog.push(`KEYPAD: Enter 4 digits before pressing # (have "${st.entry}")`);
        return { solvedNow: false, strike: false };
      }
      if (!otherModulesSolved) {
        st.entry = '';
        out.eventLog.push('KEYPAD STRIKE! Disarm all 4 other modules before entering final PIN!');
        return { solvedNow: false, strike: true };
      }
      if (st.entry === st.targetPin) {
        st.solved = true;
        out.coreScreen.keypadEntry = 'DISARMED';
        out.eventLog.push(`KEYPAD SOLVED! Final PIN ${st.targetPin} accepted.`);
        return { solvedNow: true, strike: false };
      } else {
        const bad = st.entry;
        st.entry = '';
        out.coreScreen.keypadEntry = '____';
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
