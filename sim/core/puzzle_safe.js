// ============================================================================
// sim/core/puzzle_safe.js — Stage 3: Homophone Word Combination Lock
// CoreS3 displays one bold capitalized word per tumbler (e.g. TWO / TOO / TO / DO).
// Mixes ABSOLUTE targets ("CW to 12") and RELATIVE DELTAS ("CW +10 clicks")!
// Leaves a dim reference pip on the 24-LED ring at the step's start detent.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createSafeState(config) {
    return {
      solved: false,
      steps: config.safeSteps.map(s => ({ ...s })),
      holdTargetMs: config.difficulty.safeHoldMs,
      step: 0,
      pos: 0,                 // Current encoder position 0..23
      stepStartPos: 0,        // Starting detent for current step (dim pulsing LED on ring)
      movedInDir: false,      // True when last movement was in required CW/CCW direction
      pulsePhase: 0,
      holdMs: 0,
    };
  }

  function currentTargetPos(st) {
    const cur = st.steps[st.step];
    if (!cur) return 0;
    if (cur.mode === 'ABS') return cur.val % 24;
    return ((st.stepStartPos + cur.dir * cur.val) % 24 + 24) % 24;
  }

  function updateSafePuzzle(st, inp, out, dtMs, active) {
    const Haptic = BombSim.HapticEffect;
    const Sfx = BombSim.SoundEffect;

    out.ringLed.fill(0);
    const cur = st.steps[st.step];
    out.coreDisplay.safeWord = cur ? cur.word : '';
    out.coreDisplay.safeStep = st.step;
    out.coreDisplay.safeTotalSteps = st.steps.length;
    out.coreDisplay.safeHoldProgress = 0;

    if (!active) {
      if (st.solved) {
        for (let i = 0; i < 24; i++) out.ringLed[i] = 0.45;
      }
      return { solvedNow: false, strike: false, softRelay: false };
    }

    const target = currentTargetPos(st);

    st.pulsePhase += dtMs * 0.006;

    if (inp.encoderDelta !== 0) {
      const delta = inp.encoderDelta;
      st.pos = ((st.pos + delta) % 24 + 24) % 24;
      st.holdMs = 0;
      out.hapticCue = Haptic.DETENT_TICK;
      out.soundCue = Sfx.DETENT;

      // Only requires approaching the target in the stated direction (overshooting &
      // nudging back then re-approaching works cleanly—no forced full revolution!)
      st.movedInDir = (delta > 0 && cur.dir > 0) || (delta < 0 && cur.dir < 0);
    }

    // Check hold-to-lock on target
    const onTarget = st.movedInDir && st.pos === target;
    if (onTarget) {
      st.holdMs += dtMs;
      out.coreDisplay.safeHoldProgress = Math.min(1, st.holdMs / st.holdTargetMs);
      if (st.holdMs >= st.holdTargetMs) {
        st.step++;
        st.stepStartPos = st.pos;
        st.movedInDir = false;
        st.holdMs = 0;

        if (st.step >= st.steps.length) {
          st.solved = true;
          out.eventLog.push('STAGE 3 COMPLETE -> Combination lock opened.');
          return { solvedNow: true, strike: false, softRelay: false };
        } else {
          out.eventLog.push(`Tumbler ${st.step}/${st.steps.length} locked at ${st.pos} -> next word: ${st.steps[st.step].word}`);
          return { solvedNow: false, strike: false, softRelay: true };
        }
      }
    }

    // Render 24-LED Circular Ring:
    //   - On DELTA steps, pulse the starting detent LED gently so player can always recount from it!
    //   - On ABS steps, keep a faint static dot at stepStartPos
    const startGlow = (cur.mode === 'DELTA')
      ? (0.22 + 0.20 * (0.5 + 0.5 * Math.sin(st.pulsePhase)))
      : 0.18;
    out.ringLed[st.stepStartPos] = startGlow;
    out.ringLed[st.pos] = 1.0;
    if (onTarget) {
      const p = st.holdMs / st.holdTargetMs;
      out.ringLed[(st.pos + 1) % 24] = Math.max(out.ringLed[(st.pos + 1) % 24], 0.5 * p);
      out.ringLed[(st.pos + 23) % 24] = Math.max(out.ringLed[(st.pos + 23) % 24], 0.5 * p);
    }

    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.currentSafeTargetPos = currentTargetPos;
  BombSim.createSafeState = createSafeState;
  BombSim.updateSafePuzzle = updateSafePuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
