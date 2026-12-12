// ============================================================================
// sim/core/puzzle_simon.js — Stage 2: 3-Phase Channel Handshake (Simon)
// CoreS3 displays a steady schematic glyph + PHASE: NORMAL / INVERTED status.
// Soft relay chime confirms each cleared round (1 -> 2 -> ... -> maxStage).
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function translateSimonColor(flashColor, glyphId, strikes, allowInversion) {
    const g = BombSim.SIMON_GLYPHS[glyphId % BombSim.SIMON_GLYPHS.length];
    const inverted = allowInversion && (strikes % 2 === 1);
    return inverted ? g.inverted[flashColor] : g.normal[flashColor];
  }

  function createSimonState(config) {
    return {
      solved: false,
      glyphId: config.simonGlyphId,
      sequence: config.simonSequence.slice(),
      maxStage: config.difficulty.simonMaxStage,
      allowInversion: config.difficulty.simonStrikeInversion,
      stage: 1,
      inputIdx: 0,
      flashIdx: 0,
      flashTimerMs: 650,
      flashLit: false,
      idleMs: 0,
      feedbackBtn: -1,
      feedbackMs: 0,
    };
  }

  function updateSimonPuzzle(st, inp, out, strikes, diff, dtMs, active) {
    const cfg = BombSim.GAME_CONFIG;
    const Sfx = BombSim.SoundEffect;
    const btnSfx = [Sfx.SIMON_R, Sfx.SIMON_Y, Sfx.SIMON_B];

    out.simonLed[0] = 0;
    out.simonLed[1] = 0;
    out.simonLed[2] = 0;
    out.coreDisplay.simonGlyphId = st.glyphId;
    out.coreDisplay.simonPhaseInverted = st.allowInversion && (strikes % 2 === 1);
    out.coreDisplay.simonRound = st.stage;
    out.coreDisplay.simonMaxRound = st.maxStage;

    if (!active) {
      if (st.solved) {
        out.simonLed[0] = 0.2;
        out.simonLed[1] = 0.2;
        out.simonLed[2] = 0.2;
      }
      return { solvedNow: false, strike: false, softRelay: false };
    }

    if (st.feedbackMs > 0) {
      st.feedbackMs = Math.max(0, st.feedbackMs - dtMs);
      if (st.feedbackBtn >= 0) out.simonLed[st.feedbackBtn] = 1.0;
    }

    for (let b = 0; b < 3; b++) {
      if (inp.simonBtnPressed[b]) {
        st.idleMs = 0;
        st.feedbackBtn = b;
        st.feedbackMs = 260;
        out.simonLed[b] = 1.0;
        out.soundCue = btnSfx[b];

        const expected = translateSimonColor(st.sequence[st.inputIdx], st.glyphId, strikes, st.allowInversion);
        if (b === expected) {
          st.inputIdx++;
          if (st.inputIdx >= st.stage) {
            if (st.stage >= st.maxStage) {
              st.solved = true;
              out.eventLog.push('STAGE 2 COMPLETE -> 3-Phase handshake locked.');
              return { solvedNow: true, strike: false, softRelay: false };
            }
            st.stage++;
            st.inputIdx = 0;
            st.flashIdx = 0;
            st.flashLit = false;
            st.flashTimerMs = 900;
            out.eventLog.push(`Simon round ${st.stage - 1}/${st.maxStage} cleared -> watch next sequence.`);
            return { solvedNow: false, strike: false, softRelay: true };
          }
        } else {
          st.inputIdx = 0;
          st.flashIdx = 0;
          st.flashLit = false;
          st.flashTimerMs = 1000;
          const names = ['RED', 'YELLOW', 'BLUE'];
          out.coreDisplay.faultText = 'PHASE MISMATCH';
          out.eventLog.push(`SIMON STRIKE! Pressed ${names[b]}, expected ${names[expected]}`);
          return { solvedNow: false, strike: true, softRelay: false };
        }
      }
    }

    if (st.feedbackMs === 0) {
      st.idleMs += dtMs;
      if (st.inputIdx === 0 || st.idleMs > 3000) {
        st.flashTimerMs -= dtMs;
        if (st.flashTimerMs <= 0) {
          if (!st.flashLit) {
            if (st.flashIdx < st.stage) {
              st.flashLit = true;
              st.flashTimerMs = diff.simonFlashOnMs;
            } else {
              st.flashIdx = 0;
              st.flashTimerMs = cfg.SIMON_REPEAT_PAUSE_MS;
            }
          } else {
            st.flashLit = false;
            st.flashIdx++;
            st.flashTimerMs = (st.flashIdx < st.stage)
              ? diff.simonFlashGapMs
              : cfg.SIMON_REPEAT_PAUSE_MS;
          }
        }
        if (st.flashLit && st.flashIdx < st.stage) {
          out.simonLed[st.sequence[st.flashIdx]] = 1.0;
        }
      }
    }

    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.translateSimonColor = translateSimonColor;
  BombSim.createSimonState = createSimonState;
  BombSim.updateSimonPuzzle = updateSimonPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
