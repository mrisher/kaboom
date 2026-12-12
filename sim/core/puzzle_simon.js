// ============================================================================
// sim/core/puzzle_simon.js — Stage 2: 3-Button Simon + CoreS3 Cryptic Glyph
// Translation table is selected by the weird vector glyph displayed on CoreS3
// and whether current strikes are EVEN (0/2/4) or ODD (1/3).
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function translateSimonColor(flashColor, glyphId, strikes) {
    const g = BombSim.SIMON_GLYPHS[glyphId % BombSim.SIMON_GLYPHS.length];
    return (strikes % 2 === 0) ? g.even[flashColor] : g.odd[flashColor];
  }

  function createSimonState(config) {
    return {
      solved: false,
      glyphId: config.simonGlyphId,
      sequence: config.simonSequence.slice(),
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

  function updateSimonPuzzle(st, inp, out, strikes, dtMs, active) {
    const cfg = BombSim.GAME_CONFIG;
    const Sfx = BombSim.SoundEffect;
    const btnSfx = [Sfx.SIMON_R, Sfx.SIMON_Y, Sfx.SIMON_B];

    out.simonLed[0] = 0;
    out.simonLed[1] = 0;
    out.simonLed[2] = 0;
    out.coreDisplay.simonGlyphId = st.glyphId;
    out.coreDisplay.simonFlashingColor = -1;

    if (!active) {
      if (st.solved) {
        out.simonLed[0] = 0.2;
        out.simonLed[1] = 0.2;
        out.simonLed[2] = 0.2;
      }
      return { solvedNow: false, strike: false };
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

        const expected = translateSimonColor(st.sequence[st.inputIdx], st.glyphId, strikes);
        if (b === expected) {
          st.inputIdx++;
          if (st.inputIdx >= st.stage) {
            if (st.stage >= cfg.SIMON_MAX_STAGE) {
              st.solved = true;
              out.eventLog.push('STAGE 2 COMPLETE -> Relay switching to Stage 3 (Safe).');
              return { solvedNow: true, strike: false };
            }
            st.stage++;
            st.inputIdx = 0;
            st.flashIdx = 0;
            st.flashLit = false;
            st.flashTimerMs = 800;
            out.eventLog.push(`Simon sequence ${st.stage - 1}/${cfg.SIMON_MAX_STAGE} accepted.`);
          }
        } else {
          st.inputIdx = 0;
          st.flashIdx = 0;
          st.flashLit = false;
          st.flashTimerMs = 1000;
          const names = ['RED', 'YELLOW', 'BLUE'];
          out.coreDisplay.faultText = 'SEQUENCE REJECTED';
          out.eventLog.push(`SIMON STRIKE! Pressed ${names[b]}, expected ${names[expected]}`);
          return { solvedNow: false, strike: true };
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
              st.flashTimerMs = cfg.SIMON_FLASH_ON_MS;
            } else {
              st.flashIdx = 0;
              st.flashTimerMs = cfg.SIMON_REPEAT_PAUSE_MS;
            }
          } else {
            st.flashLit = false;
            st.flashIdx++;
            st.flashTimerMs = (st.flashIdx < st.stage)
              ? cfg.SIMON_FLASH_GAP_MS
              : cfg.SIMON_REPEAT_PAUSE_MS;
          }
        }
        if (st.flashLit && st.flashIdx < st.stage) {
          const c = st.sequence[st.flashIdx];
          out.simonLed[c] = 1.0;
          out.coreDisplay.simonFlashingColor = c;
        }
      }
    }

    return { solvedNow: false, strike: false };
  }

  BombSim.translateSimonColor = translateSimonColor;
  BombSim.createSimonState = createSimonState;
  BombSim.updateSimonPuzzle = updateSimonPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
