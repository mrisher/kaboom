// ============================================================================
// sim/core/puzzle_morse.js — Step 6a: Morse Beacon (8mm RGB LED) + TX Keycap
// Flashes a 4-letter word on the dimmed amber beacon; player taps back the
// 2-letter reply code from the manual on the mechanical TX switch.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Pre-compiles a word into a flat array of [onBool, durationUnits] segments
   * (mirrors a static uint8_t timing table in C++ firmware).
   */
  function buildMorseTimeline(word) {
    const alpha = BombSim.MORSE_ALPHA;
    const segs = [];
    for (let i = 0; i < word.length; i++) {
      const code = alpha[word[i]] || '';
      for (let j = 0; j < code.length; j++) {
        segs.push({ on: true, units: code[j] === '-' ? 3 : 1 });
        if (j < code.length - 1) segs.push({ on: false, units: 1 }); // Intra-letter gap
      }
      if (i < word.length - 1) segs.push({ on: false, units: 3 });   // Inter-letter gap
    }
    segs.push({ on: false, units: 8 }); // Word repeat pause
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
      expectedReply: config.morseEntry.reply,
      timeline: buildMorseTimeline(config.morseEntry.word),
      segIdx: 0,
      segTimerMs: 0,

      // TX tap decoder state
      wasDown: false,
      pressMs: 0,
      releaseMs: 0,
      currentSymbols: '',
      decodedLetters: '',
    };
  }

  function updateMorsePuzzle(st, inp, out, dtMs) {
    const cfg = BombSim.GAME_CONFIG;
    const Sfx = BombSim.SoundEffect;

    if (st.solved) {
      out.morseLedRgb = [30, 220, 80];    // Solid green beacon when solved
      out.morseBtnLedRgb = [20, 140, 50];
      out.coreScreen.morseBuffer = st.expectedReply + ' ✓';
      return { solvedNow: false, strike: false };
    }

    // --- 1. Beacon playback on 8 mm RGB LED ---
    const seg = st.timeline[st.segIdx];
    st.segTimerMs += dtMs;
    if (st.segTimerMs >= seg.units * cfg.MORSE_UNIT_MS) {
      st.segTimerMs = 0;
      st.segIdx = (st.segIdx + 1) % st.timeline.length;
    }
    out.morseLedRgb = st.timeline[st.segIdx].on ? [255, 165, 25] : [14, 8, 2];

    // --- 2. TX Keycap press/release timing decoder ---
    if (inp.morseBtnDown) {
      if (!st.wasDown) {
        st.pressMs = 0;
        out.soundCue = Sfx.MORSE_TONE;
      }
      st.pressMs += dtMs;
      st.releaseMs = 0;
      // Echo white/cyan on Mech Keycap LED while held
      out.morseBtnLedRgb = (st.pressMs >= cfg.MORSE_TX_DASH_THRESHOLD_MS)
        ? [80, 200, 255]
        : [230, 240, 255];
    } else {
      out.morseBtnLedRgb = [12, 16, 24];
      if (st.wasDown) {
        // Button just released: classify dot vs dash
        const sym = (st.pressMs >= cfg.MORSE_TX_DASH_THRESHOLD_MS) ? '-' : '.';
        st.currentSymbols += sym;
        st.pressMs = 0;
        st.releaseMs = 0;
      } else if (st.currentSymbols.length > 0 || st.decodedLetters.length > 0) {
        st.releaseMs += dtMs;

        // End of a letter?
        if (st.currentSymbols.length > 0 && st.releaseMs >= cfg.MORSE_TX_LETTER_GAP_MS) {
          const ch = decodeMorseLetter(st.currentSymbols);
          st.decodedLetters += ch;
          out.eventLog.push(`Morse TX decoded '${st.currentSymbols}' -> '${ch}' (buf: ${st.decodedLetters})`);
          st.currentSymbols = '';

          // Auto-evaluate as soon as expected reply length is reached!
          if (st.decodedLetters.length >= st.expectedReply.length) {
            const attempt = st.decodedLetters;
            st.decodedLetters = '';
            st.releaseMs = 0;
            if (attempt === st.expectedReply) {
              st.solved = true;
              out.eventLog.push(`MORSE SOLVED! Replied "${attempt}" to "${st.word}".`);
              return { solvedNow: true, strike: false };
            } else {
              out.eventLog.push(`MORSE STRIKE! Tapped "${attempt}", expected "${st.expectedReply}"`);
              return { solvedNow: false, strike: true };
            }
          }
        }

        // Timeout clears stale partial buffer
        if (st.decodedLetters.length > 0 && st.releaseMs >= cfg.MORSE_TX_WORD_GAP_MS) {
          st.decodedLetters = '';
          st.currentSymbols = '';
          st.releaseMs = 0;
        }
      }
    }

    st.wasDown = inp.morseBtnDown;
    out.coreScreen.morseBuffer = (st.decodedLetters + ' ' + st.currentSymbols).trim();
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
