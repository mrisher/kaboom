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
    // Crisp pure-WHITE start-of-word sync pulse followed by a clean gap before Letter 1
    segs.push({ kind: 'sync', units: 1.5 });
    segs.push({ kind: 'off',  units: 4.0 });
    for (let i = 0; i < word.length; i++) {
      const code = alpha[word[i]] || '';
      for (let j = 0; j < code.length; j++) {
        segs.push({ kind: 'on', units: code[j] === '-' ? 3 : 1 });
        if (j < code.length - 1) segs.push({ kind: 'off', units: 1 });
      }
      if (i < word.length - 1) segs.push({ kind: 'off', units: 3.5 });
    }
    // Long unambiguous dark pause before word repeats
    segs.push({ kind: 'off', units: 12 });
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

    // 1. RGB Beacon playback on 8 mm LED (pure WHITE sync blip -> colored Morse letters -> long pause)
    const seg = st.timeline[st.segIdx];
    st.segTimerMs += dtMs;
    if (st.segTimerMs >= seg.units * diff.morseUnitMs) {
      st.segTimerMs = 0;
      st.segIdx = (st.segIdx + 1) % st.timeline.length;
    }
    const curKind = st.timeline[st.segIdx].kind;
    out.coreDisplay.morseBeaconOn = (curKind === 'on');
    const [cr, cg, cb] = st.cfg.beaconColor.rgb;
    if (curKind === 'sync') {
      out.morseLedRgb = [245, 250, 255]; // Unmistakable pure-white start-of-word sync pulse!
    } else if (curKind === 'on') {
      out.morseLedRgb = [cr, cg, cb];
    } else {
      out.morseLedRgb = [8, 8, 12];
    }

    // 2. Human-friendly Mechanical Keycap TX Decoder
    out.coreDisplay.morseTxDown = inp.morseBtnDown;
    if (inp.morseBtnDown) {
      if (!st.wasDown) {
        st.pressMs = 0;
        st.crossedDash = false;
        out.soundCue = Sfx.MORSE_DOT;
      }
      st.pressMs += dtMs;
      st.releaseMs = 0;

      // Live dot -> dash crossover cue (LED flips WHITE -> CYAN + soft haptic tick!)
      if (!st.crossedDash && st.pressMs >= diff.morseTxDashMs) {
        st.crossedDash = true;
        out.soundCue = Sfx.MORSE_DASH;
        out.hapticCue = Haptic.DASH_TICK;
      }
      out.coreDisplay.morseTxIsDash = st.crossedDash;
      out.morseBtnLedRgb = st.crossedDash ? [50, 215, 255] : [240, 245, 255];
    } else {
      out.morseBtnLedRgb = [12, 16, 24];
      if (st.wasDown) {
        // Ignore sub-debounce glitches (< 25 ms)
        if (st.pressMs >= BombSim.GAME_CONFIG.MORSE_DEBOUNCE_MS) {
          st.rawBuffer += st.crossedDash ? '-' : '.';
          out.coreDisplay.morseTxTapCount = st.rawBuffer.length;
        }
        st.pressMs = 0;
        st.crossedDash = false;
        st.releaseMs = 0;
      } else if (st.rawBuffer.length > 0) {
        st.releaseMs += dtMs;
        // Submit automatically after idle pause (or early if exact match already complete!)
        const exactMatchReady = (st.rawBuffer === st.cfg.targetRawDots && st.releaseMs >= 650);
        if (exactMatchReady || st.releaseMs >= diff.morseSubmitPauseMs) {
          const attempt = st.rawBuffer;
          st.rawBuffer = '';
          st.releaseMs = 0;
          out.coreDisplay.morseTxTapCount = 0;

          if (attempt === st.cfg.targetRawDots) {
            st.solved = true;
            out.eventLog.push(`STAGE 4 COMPLETE -> Morse reply "${st.cfg.targetReply}" (${attempt}) accepted!`);
            return { solvedNow: true, strike: false };
          } else {
            out.coreDisplay.faultText = 'RF REPLY REJECTED';
            out.eventLog.push(`MORSE STRIKE! Tapped "${attempt}", expected "${st.cfg.targetRawDots}" (${st.cfg.targetReply})`);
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
