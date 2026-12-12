// ============================================================================
// sim/core/puzzle_voice.js — Optional Radio Voice Dispatch (NATO Phonetic PIN)
// 1:1 mirror of firmware/cores3/src/core/puzzles.cpp updateVoicePinPuzzle().
// Zero DOM dependencies.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createVoicePinState(config) {
    return {
      solved: false,
      cfg: config.voicePin,
      step: 0,         // 0..7 = pair*2 + (0=A, 1=B), 8 = repeat pause
      timerMs: 350,
      speakVisMs: 0,
      entered: '',
    };
  }

  function updateVoicePinPuzzle(st, inp, out, dtMs, active) {
    out.coreDisplay.voiceActivePair = st.step < 8 ? Math.floor(st.step / 2) : 4;
    out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
    out.coreDisplay.voiceEntered = st.entered;

    if (!active || st.solved) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    if (st.speakVisMs > 0) {
      st.speakVisMs = Math.max(0, st.speakVisMs - dtMs);
      out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
    }

    // 1. NATO Voice broadcast scheduler
    st.timerMs -= dtMs;
    if (st.timerMs <= 0) {
      if (st.step < 8) {
        const pairIdx = Math.floor(st.step / 2);
        const secondWord = (st.step % 2) === 1;
        const pair = st.cfg.pairs[pairIdx];
        out.voiceSpeakChar = secondWord ? pair.b : pair.a;
        st.speakVisMs = 580;
        out.coreDisplay.voiceActivePair = pairIdx;
        out.coreDisplay.voiceSpeaking = true;
        st.step++;
        if (!secondWord) {
          st.timerMs = 880;
        } else if (st.step < 8) {
          st.timerMs = 1550;
        } else {
          st.timerMs = 2600;
        }
      } else {
        out.voiceSpeakChar = '!';
        st.step = 0;
        st.timerMs = 360;
        out.coreDisplay.voiceActivePair = 4;
      }
    }

    // 2. 12-Key Override Keypad PIN Entry (* = clear, # = replay)
    const k = inp.keypadKeyPressed;
    if (!k) return { solvedNow: false, strike: false, softRelay: false };

    out.soundCue = BombSim.SoundEffect.KEY_BEEP;
    out.hapticCue = BombSim.HapticEffect.BUTTON_TAP;

    if (k === '*') {
      st.entered = '';
      out.coreDisplay.voiceEntered = '';
      return { solvedNow: false, strike: false, softRelay: false };
    }
    if (k === '#') {
      out.voiceSpeakChar = '!';
      st.step = 0;
      st.timerMs = 260;
      return { solvedNow: false, strike: false, softRelay: false };
    }
    if (k >= '0' && k <= '9' && st.entered.length < 4) {
      st.entered += k;
      out.coreDisplay.voiceEntered = st.entered;
      if (st.entered.length === 4) {
        if (st.entered === st.cfg.expectedPin) {
          st.solved = true;
          out.eventLog.push(`VOICE DISPATCH COMPLETE -> PIN ${st.entered} accepted!`);
          return { solvedNow: true, strike: false, softRelay: false };
        } else {
          out.eventLog.push(`VOICE DISPATCH FAULT -> Entered ${st.entered}, expected ${st.cfg.expectedPin}`);
          st.entered = '';
          out.coreDisplay.voiceEntered = '';
          out.coreDisplay.faultText = 'DISPATCH PIN FAULT';
          return { solvedNow: false, strike: true, softRelay: false };
        }
      }
    }

    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.createVoicePinState = createVoicePinState;
  BombSim.updateVoicePinPuzzle = updateVoicePinPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
