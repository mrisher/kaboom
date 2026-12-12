// ============================================================================
// sim/core/puzzle_morse.js — Stage 4: 3-Letter RGB Beacon + 3x3 Word Grid
// Human-friendly gap-tolerant software Morse decoder:
//   - Keycap RGB LED flips WHITE (dot) -> CYAN + haptic tick (dash) live!
//   - Submits concatenated raw dot/dash pattern after idle pause (no fragile
//     inter-letter gap timeouts!).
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
      if (i < word.length - 1) segs.push({ on: false, units: 3.5 });
    }
    // Long unambiguous dark pause (~3.4s on Normal) between word repetitions
    segs.push({ on: false, units: 14 });
    return segs;
  }

  function createMorseState(config) {
    return {
      solved: false,
      cfg: config.morse,
      diff: config.difficulty,
      timeline: buildMorseTimeline(config.morse.beaconWord),
      segIdx: 0,
      segTimerMs: 0,

      // Human-friendly TX decoder
      wasDown: false,
      pressMs: 0,
      crossedDash: false,
      releaseMs: 0,
      rawBuffer: '', // Concatenated '.' and '-' string
    };
  }

  function updateMorsePuzzle(st, inp, out, dtMs, active) {
    const Sfx = BombSim.SoundEffect;
    const Haptic = BombSim.HapticEffect;
    const diff = st.diff;

    out.coreDisplay.morseGrid = st.cfg.grid;
    out.coreDisplay.morseShowRawDots = diff.morseShowRawDotsOnScreen;
    out.coreDisplay.morseShowReplyCode = diff.id <= 1; // Easy & Normal show reply; Hard shows word only!
    out.coreDisplay.morseBeaconColorRgb = st.cfg.beaconColor.rgb;
    out.coreDisplay.morseTxDown = false;
    out.coreDisplay.morseTxIsDash = false;
    out.coreDisplay.morseBeaconOn = false;
    out.coreDisplay.morseTxTapCount = st.rawBuffer.length;

    if (!active) {
      out.morseLedRgb = st.solved ? [25, 180, 70] : [0, 0, 0];
      out.morseBtnLedRgb = st.solved ? [12, 70, 28] : [0, 0, 0];
      return { solvedNow: false, strike: false };
    }

    // 1. RGB Beacon playback on 8 mm LED (colored Morse letters -> long 14-unit pause)
    const seg = st.timeline[st.segIdx];
    st.segTimerMs += dtMs;
    if (st.segTimerMs >= seg.units * diff.morseUnitMs) {
      st.segTimerMs = 0;
      st.segIdx = (st.segIdx + 1) % st.timeline.length;
    }
    const beaconOn = st.timeline[st.segIdx].on;
    out.coreDisplay.morseBeaconOn = beaconOn;
    const [cr, cg, cb] = st.cfg.beaconColor.rgb;
    out.morseLedRgb = beaconOn ? [cr, cg, cb] : [8, 8, 12];

    // 2. Clean Mechanical Keycap TX Decoder (captures even ultra-fast clicks; logs timing to console + Serial Log)
    out.coreDisplay.morseTxDown = inp.morseBtnDown;
    if (inp.morseQuickTap && !inp.morseBtnDown && !st.wasDown) {
      // Captured an ultra-fast click (< 20 ms between ticks) cleanly as a dot!
      st.rawBuffer += '.';
      st.releaseMs = 0;
      out.soundCue = Sfx.MORSE_DOT;
      out.morseBtnLedRgb = [240, 245, 255];
      out.coreDisplay.morseTxTapCount = st.rawBuffer.length;
      const msg = `MORSE TAP (<20ms) -> '.' | buf="${st.rawBuffer}" (target="${st.cfg.targetRawDots}")`;
      out.eventLog.push(msg);
      if (typeof console !== 'undefined') console.log('[BombSim]', msg);
    } else if (inp.morseBtnDown) {
      if (!st.wasDown) {
        st.pressMs = 0;
        out.soundCue = Sfx.MORSE_DOT;
      }
      st.pressMs += dtMs;
      st.releaseMs = 0;
      out.morseBtnLedRgb = [240, 245, 255];
    } else {
      out.morseBtnLedRgb = [12, 16, 24];
      if (st.wasDown) {
        if (st.pressMs >= BombSim.GAME_CONFIG.MORSE_DEBOUNCE_MS) {
          const sym = (st.pressMs >= diff.morseTxDashMs) ? '-' : '.';
          st.rawBuffer += sym;
          out.coreDisplay.morseTxTapCount = st.rawBuffer.length;
          const msg = `MORSE UP (${st.pressMs}ms, dash>=${diff.morseTxDashMs}ms) -> '${sym}' | buf="${st.rawBuffer}" (target="${st.cfg.targetRawDots}")`;
          out.eventLog.push(msg);
          if (typeof console !== 'undefined') console.log('[BombSim]', msg);
        } else {
          if (typeof console !== 'undefined') console.log(`[BombSim] MORSE IGNORED (${st.pressMs}ms < ${BombSim.GAME_CONFIG.MORSE_DEBOUNCE_MS}ms debounce)`);
        }
        st.pressMs = 0;
        st.releaseMs = 0;
      } else if (st.rawBuffer.length > 0) {
        st.releaseMs += dtMs;
        const exactMatchReady = (st.rawBuffer === st.cfg.targetRawDots && st.releaseMs >= 550);
        if (exactMatchReady || st.releaseMs >= diff.morseSubmitPauseMs) {
          const attempt = st.rawBuffer;
          st.rawBuffer = '';
          st.releaseMs = 0;
          out.coreDisplay.morseTxTapCount = 0;

          if (attempt === st.cfg.targetRawDots) {
            st.solved = true;
            const msg = `STAGE 4 COMPLETE -> Morse reply "${st.cfg.targetReply}" (${attempt}) accepted!`;
            out.eventLog.push(msg);
            if (typeof console !== 'undefined') console.log('[BombSim]', msg);
            return { solvedNow: true, strike: false };
          } else {
            out.coreDisplay.faultText = 'RF REPLY REJECTED';
            const msg = `MORSE STRIKE! Tapped "${attempt}", expected "${st.cfg.targetRawDots}" (${st.cfg.targetReply})`;
            out.eventLog.push(msg);
            if (typeof console !== 'undefined') console.log('[BombSim]', msg);
            return { solvedNow: false, strike: true };
          }
        }
      }
    }

    st.wasDown = inp.morseBtnDown;
    return { solvedNow: false, strike: false };
  }

  BombSim.buildMorseTimeline = buildMorseTimeline;
  BombSim.createMorseState = createMorseState;
  BombSim.updateMorsePuzzle = updateMorsePuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
