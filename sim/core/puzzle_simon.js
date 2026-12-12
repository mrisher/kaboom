// ============================================================================
// sim/core/puzzle_simon.js — Step 4: 3-Button Simon (Red=0, Yellow=1, Blue=2)
// Uses KTaNE-style rule translation based on Serial Vowel + Current Strikes!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  // Translation tables: flashColor (0=R, 1=Y, 2=B) -> expectedPressColor
  const TABLE_VOWEL = [
    [2, 0, 1], // 0 strikes: R->B, Y->R, B->Y
    [1, 2, 0], // 1 strike:  R->Y, Y->B, B->R
    [0, 2, 1], // 2 strikes: R->R, Y->B, B->Y
  ];

  const TABLE_NO_VOWEL = [
    [1, 2, 0], // 0 strikes: R->Y, Y->B, B->R
    [2, 1, 0], // 1 strike:  R->B, Y->Y, B->R
    [1, 0, 2], // 2 strikes: R->Y, Y->R, B->B
  ];

  function translateSimonColor(flashColor, serialHasVowel, strikes) {
    const row = Math.min(2, Math.max(0, strikes));
    return serialHasVowel ? TABLE_VOWEL[row][flashColor] : TABLE_NO_VOWEL[row][flashColor];
  }

  function createSimonState(config) {
    return {
      solved: false,
      sequence: config.simonSequence.slice(),
      serialHasVowel: config.serialHasVowel,
      stage: 1,           // Current sequence length 1..4
      inputIdx: 0,        // Player's progress in current stage
      flashIdx: 0,        // Index currently flashing
      flashTimerMs: 600,  // Countdown for flash playback
      flashLit: false,
      idleMs: 0,          // Replays flash sequence when idle
      feedbackBtn: -1,
      feedbackMs: 0,
    };
  }

  function updateSimonPuzzle(st, inp, out, strikes, dtMs) {
    const cfg = BombSim.GAME_CONFIG;
    const Sfx = BombSim.SoundEffect;
    const btnSfx = [Sfx.SIMON_R, Sfx.SIMON_Y, Sfx.SIMON_B];

    // Default LEDs off
    out.simonLed[0] = 0;
    out.simonLed[1] = 0;
    out.simonLed[2] = 0;

    if (st.solved) {
      // Gentle steady glow on all 3 LEDs when solved
      out.simonLed[0] = 0.25;
      out.simonLed[1] = 0.25;
      out.simonLed[2] = 0.25;
      return { solvedNow: false, strike: false };
    }

    // Handle active button feedback glow
    if (st.feedbackMs > 0) {
      st.feedbackMs = Math.max(0, st.feedbackMs - dtMs);
      if (st.feedbackBtn >= 0) out.simonLed[st.feedbackBtn] = 1.0;
    }

    // Check player button presses (0=R, 1=Y, 2=B)
    for (let b = 0; b < 3; b++) {
      if (inp.simonBtnPressed[b]) {
        st.idleMs = 0;
        st.feedbackBtn = b;
        st.feedbackMs = 260;
        out.simonLed[b] = 1.0;
        out.soundCue = btnSfx[b];

        const expected = translateSimonColor(st.sequence[st.inputIdx], st.serialHasVowel, strikes);
        if (b === expected) {
          st.inputIdx++;
          if (st.inputIdx >= st.stage) {
            if (st.stage >= cfg.SIMON_MAX_STAGE) {
              st.solved = true;
              out.eventLog.push('SIMON SOLVED! All 4 stages complete.');
              return { solvedNow: true, strike: false };
            }
            st.stage++;
            st.inputIdx = 0;
            st.flashIdx = 0;
            st.flashLit = false;
            st.flashTimerMs = 800; // Brief pause before next longer sequence
            out.eventLog.push(`Simon stage ${st.stage - 1} cleared -> stage ${st.stage}/${cfg.SIMON_MAX_STAGE}`);
          }
        } else {
          // Strike! Reset player input for current stage and replay sequence
          st.inputIdx = 0;
          st.flashIdx = 0;
          st.flashLit = false;
          st.flashTimerMs = 1000;
          const names = ['RED', 'YELLOW', 'BLUE'];
          out.eventLog.push(`SIMON STRIKE! Pressed ${names[b]}, expected ${names[expected]}`);
          return { solvedNow: false, strike: true };
        }
      }
    }

    // Playback flash sequence while player isn't actively pressing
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
          out.simonLed[st.sequence[st.flashIdx]] = 1.0;
        }
      }
    }

    return { solvedNow: false, strike: false };
  }

  BombSim.SIMON_TABLE_VOWEL = TABLE_VOWEL;
  BombSim.SIMON_TABLE_NO_VOWEL = TABLE_NO_VOWEL;
  BombSim.translateSimonColor = translateSimonColor;
  BombSim.createSimonState = createSimonState;
  BombSim.updateSimonPuzzle = updateSimonPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
