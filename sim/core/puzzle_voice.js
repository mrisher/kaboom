// ============================================================================
// sim/core/puzzle_voice.js — Optional Shortwave Numbers Station Tuner
// Tune rotary encoder to hidden frequency -> hear repeated 3-word vintage
// NATO phrase -> Expert looks up 4-digit code in manual -> enter on keypad.
// 1:1 mirror of firmware/cores3/src/core/puzzles.cpp updateVoicePinPuzzle().
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createVoicePinState(config) {
    return {
      solved: false,
      cfg: config.voicePin,
      tunedChan: 0,
      wasLocked: false,
      step: 0,       // 0 = chime, 1..3 = words 0..2
      timerMs: 350,
      speakVisMs: 0,
      pulsePhase: 0,
      entered: '',
    };
  }

  function updateVoicePinPuzzle(st, inp, out, dtMs, active) {
    if (!active || st.solved) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    const STEPS = BombSim.GAME_CONFIG.SAFE_STEPS; // 24

    // 1. Rotary Encoder Shortwave Tuning (0..23 -> 4.10 .. 8.70 MHz)
    if (inp.encoderDelta !== 0) {
      st.tunedChan = ((st.tunedChan + inp.encoderDelta) % STEPS + STEPS) % STEPS;
      out.radioDialMoved = true;
      out.hapticCue = BombSim.HapticEffect.DETENT_TICK;
    }

    const rawDiff = Math.abs(st.tunedChan - st.cfg.targetChan);
    const dist = Math.min(rawDiff, STEPS - rawDiff);
    let signal = 0.03;
    if (dist === 0)      signal = 1.00;
    else if (dist === 1) signal = 0.62;
    else if (dist === 2) signal = 0.34;
    else if (dist === 3) signal = 0.15;
    const locked = (dist === 0);

    out.radioActive = true;
    out.radioSignal = signal;
    out.radioDist = dist;

    out.coreDisplay.voiceTunedChan = st.tunedChan;
    out.coreDisplay.voiceSignal = signal;
    out.coreDisplay.voiceLocked = locked;
    out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
    out.coreDisplay.voiceEntered = st.entered;

    // Drive 24-LED Circular Ring as frequency dial + tuning lock eye
    st.pulsePhase += dtMs * 0.008;
    out.ringLed.fill(0);
    out.ringLed[st.tunedChan] = 1.0;
    if (dist <= 2) {
      const flare = locked
        ? (0.45 + 0.35 * (0.5 + 0.5 * Math.sin(st.pulsePhase)))
        : (0.28 * signal);
      out.ringLed[(st.tunedChan + 1) % 24] = flare;
      out.ringLed[(st.tunedChan + 23) % 24] = flare;
      if (locked) {
        out.ringLed[(st.tunedChan + 2) % 24] = flare * 0.45;
        out.ringLed[(st.tunedChan + 22) % 24] = flare * 0.45;
      }
    }

    // Crisp squelch + immediate chime on carrier lock!
    if (locked && !st.wasLocked) {
      out.voiceSpeakChar = '!';
      out.hapticCue = BombSim.HapticEffect.BUTTON_TAP;
      st.step = 0;
      st.timerMs = 260;
    }
    st.wasLocked = locked;

    if (st.speakVisMs > 0) {
      st.speakVisMs = Math.max(0, st.speakVisMs - dtMs);
      out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
    }

    // 2. Repeating 3-Word Numbers Station Broadcast (audible within +-2 clicks)
    if (dist <= 2) {
      st.timerMs -= dtMs;
      if (st.timerMs <= 0) {
        if (st.step === 0) {
          out.voiceSpeakChar = '~';
          st.speakVisMs = 460;
          st.step = 1;
          st.timerMs = 680;
        } else {
          const wIdx = st.step - 1;
          out.voiceSpeakChar = st.cfg.words[wIdx];
          st.speakVisMs = 600;
          st.step++;
          if (st.step <= 3) {
            st.timerMs = 960;
          } else {
            st.step = 0;
            st.timerMs = 2200;
          }
        }
        out.coreDisplay.voiceSpeaking = true;
      }
    } else {
      st.step = 0;
      st.timerMs = 300;
    }

    // 3. 12-Key Override Keypad PIN Entry (* = clear, # = replay)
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
      if (dist <= 2) {
        out.voiceSpeakChar = '!';
        st.step = 0;
        st.timerMs = 220;
      }
      return { solvedNow: false, strike: false, softRelay: false };
    }
    if (k >= '0' && k <= '9' && st.entered.length < 4) {
      st.entered += k;
      out.coreDisplay.voiceEntered = st.entered;
      if (st.entered.length === 4) {
        if (st.entered === st.cfg.expectedPin) {
          st.solved = true;
          out.eventLog.push(`NUMBERS STATION COMPLETE -> Code ${st.entered} accepted!`);
          return { solvedNow: true, strike: false, softRelay: false };
        } else {
          out.eventLog.push(`NUMBERS STATION FAULT -> Entered ${st.entered}, expected ${st.cfg.expectedPin}`);
          st.entered = '';
          out.coreDisplay.voiceEntered = '';
          out.coreDisplay.faultText = 'DISPATCH CODE FAULT';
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
