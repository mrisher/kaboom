// ============================================================================
// sim/core/puzzle_morse.js — Stage 4: Morse Beacon + RF Carrier Scope TX
// Only transmits/decodes once Stage 4 is active!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function buildMorseTimeline(word) {
    const alpha = BombSim.MORSE_ALPHA;
    const segs = [];
    for (let i = 0; i < word.length; i++) {
      const code = alpha[word[i]] || '';
      for (let j = 0; j < code.length; j++) {
        segs.push({ on: true, units: code[j] === '-' ? 3 : 1 });
        if (j < code.length - 1) segs.push({ on: false, units: 1 });
      }
      if (i < word.length - 1) segs.push({ on: false, units: 3 });
    }
    segs.push({ on: false, units: 8 });
    return segs;
  }

  function decodeMorseLetter(symbols) {
    const alpha = BombSim.MORSE_ALPHA;
    const keys = Object.keys(alpha);
    for (let i = 0; i < keys.length; i++) {
      if (alpha[keys[i]] === symbols) return keys[i];
    }
    return '?';
  }

  function createMorseState(config) {
    return {
      solved: false,
      word: config.morseEntry.word,
      freq: config.morseEntry.freq,
      expectedReply: config.morseEntry.reply,
      timeline: buildMorseTimeline(config.morseEntry.word),
      segIdx: 0,
      segTimerMs: 0,
      wasDown: false,
      pressMs: 0,
      releaseMs: 0,
      currentSymbols: '',
      decodedLetters: '',
    };
  }

  function updateMorsePuzzle(st, inp, out, dtMs, active) {
    const cfg = BombSim.GAME_CONFIG;
    const Sfx = BombSim.SoundEffect;

    out.coreDisplay.morseFreq = st.freq;
    out.coreDisplay.morseTxDown = false;
    out.coreDisplay.morseBeaconOn = false;

    if (!active) {
      out.morseLedRgb = st.solved ? [20, 160, 60] : [0, 0, 0];
      out.morseBtnLedRgb = st.solved ? [12, 70, 28] : [0, 0, 0];
      return { solvedNow: false, strike: false };
    }

    // 1. Beacon playback on 8 mm RGB LED
    const seg = st.timeline[st.segIdx];
    st.segTimerMs += dtMs;
    if (st.segTimerMs >= seg.units * cfg.MORSE_UNIT_MS) {
      st.segTimerMs = 0;
      st.segIdx = (st.segIdx + 1) % st.timeline.length;
    }
    const beaconOn = st.timeline[st.segIdx].on;
    out.coreDisplay.morseBeaconOn = beaconOn;
    out.morseLedRgb = beaconOn ? [255, 165, 25] : [14, 8, 2];

    // 2. TX Keycap press/release decoder
    out.coreDisplay.morseTxDown = inp.morseBtnDown;
    if (inp.morseBtnDown) {
      if (!st.wasDown) {
        st.pressMs = 0;
        out.soundCue = Sfx.MORSE_TONE;
      }
      st.pressMs += dtMs;
      st.releaseMs = 0;
      out.morseBtnLedRgb = (st.pressMs >= cfg.MORSE_TX_DASH_THRESHOLD_MS)
        ? [80, 200, 255]
        : [230, 240, 255];
    } else {
      out.morseBtnLedRgb = [12, 16, 24];
      if (st.wasDown) {
        const sym = (st.pressMs >= cfg.MORSE_TX_DASH_THRESHOLD_MS) ? '-' : '.';
        st.currentSymbols += sym;
        st.pressMs = 0;
        st.releaseMs = 0;
      } else if (st.currentSymbols.length > 0 || st.decodedLetters.length > 0) {
        st.releaseMs += dtMs;
        if (st.currentSymbols.length > 0 && st.releaseMs >= cfg.MORSE_TX_LETTER_GAP_MS) {
          const ch = decodeMorseLetter(st.currentSymbols);
          st.decodedLetters += ch;
          out.eventLog.push(`Morse TX decoded '${st.currentSymbols}' -> '${ch}'`);
          st.currentSymbols = '';

          if (st.decodedLetters.length >= st.expectedReply.length) {
            const attempt = st.decodedLetters;
            st.decodedLetters = '';
            st.releaseMs = 0;
            if (attempt === st.expectedReply) {
              st.solved = true;
              out.eventLog.push(`STAGE 4 COMPLETE -> RF reply "${attempt}" accepted.`);
              return { solvedNow: true, strike: false };
            } else {
              out.coreDisplay.faultText = 'RF HANDSHAKE FAIL';
              out.eventLog.push(`MORSE STRIKE! Tapped "${attempt}", expected "${st.expectedReply}"`);
              return { solvedNow: false, strike: true };
            }
          }
        }
        if (st.decodedLetters.length > 0 && st.releaseMs >= cfg.MORSE_TX_WORD_GAP_MS) {
          st.decodedLetters = '';
          st.currentSymbols = '';
          st.releaseMs = 0;
        }
      }
    }

    st.wasDown = inp.morseBtnDown;
    out.coreDisplay.morseBuffer = (st.decodedLetters + ' ' + st.currentSymbols).trim();
    return { solvedNow: false, strike: false };
  }

  BombSim.buildMorseTimeline = buildMorseTimeline;
  BombSim.decodeMorseLetter = decodeMorseLetter;
  BombSim.createMorseState = createMorseState;
  BombSim.updateMorsePuzzle = updateMorsePuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
