// ============================================================================
// sim/core/puzzle_safe.js — Stage 3: 24-LED Safe Cracker + Seismic Scope
// Only wakes up once Stage 3 is active! Feeds tumbler proximity to CoreS3 CRT.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createSafeState(config) {
    return {
      solved: false,
      targets: config.safeTargets.slice(),
      dirs: config.safeDirs.slice(),
      step: 0,
      pos: 0,
      movedInRequiredDir: false,
      holdMs: 0,
      lockedPositions: [],
    };
  }

  function circularDist(a, b) {
    const d = Math.abs(a - b);
    return Math.min(d, 24 - d);
  }

  function updateSafePuzzle(st, inp, out, dtMs, active) {
    const cfg = BombSim.GAME_CONFIG;
    const Haptic = BombSim.HapticEffect;
    const Sfx = BombSim.SoundEffect;

    out.ringLed.fill(0);
    out.coreDisplay.safePos = st.pos;
    out.coreDisplay.safeTumblersLocked = st.step;
    out.coreDisplay.safeHoldProgress = 0;
    out.coreDisplay.safeProximity = 0;

    if (!active) {
      if (st.solved) {
        for (let i = 0; i < 24; i++) out.ringLed[i] = 0.45;
      }
      return { solvedNow: false, strike: false };
    }

    const requiredDir = st.dirs[st.step];
    const target = st.targets[st.step];

    if (inp.encoderDelta !== 0) {
      const delta = inp.encoderDelta;
      st.pos = ((st.pos + delta) % 24 + 24) % 24;
      st.holdMs = 0;

      out.hapticCue = (st.pos === target) ? Haptic.BUTTON_TAP : Haptic.DETENT_TICK;
      out.soundCue = Sfx.DETENT;

      if ((delta > 0 && requiredDir > 0) || (delta < 0 && requiredDir < 0)) {
        st.movedInRequiredDir = true;
      } else {
        st.movedInRequiredDir = false;
      }
    }

    // Subtle seismic resonance rises when within 3 detents of target
    const dist = circularDist(st.pos, target);
    out.coreDisplay.safeProximity = dist <= 3 ? (1.0 - dist / 4.0) : 0.08;
    out.coreDisplay.safePos = st.pos;

    if (st.movedInRequiredDir && st.pos === target) {
      st.holdMs += dtMs;
      out.coreDisplay.safeHoldProgress = Math.min(1, st.holdMs / cfg.SAFE_HOLD_MS);
      if (st.holdMs >= cfg.SAFE_HOLD_MS) {
        st.lockedPositions.push(target);
        st.step++;
        st.holdMs = 0;
        st.movedInRequiredDir = false;
        out.coreDisplay.safeTumblersLocked = st.step;

        if (st.step >= cfg.SAFE_COMBO_LEN) {
          st.solved = true;
          out.eventLog.push(`STAGE 3 COMPLETE -> Safe unlocked [${st.targets.join(' → ')}].`);
          return { solvedNow: true, strike: false };
        } else {
          out.hapticCue = Haptic.BUTTON_TAP;
          out.soundCue = Sfx.RELAY_SOFT;
          const dirStr = st.dirs[st.step] > 0 ? 'CW' : 'CCW';
          out.eventLog.push(`Safe tumbler ${st.step}/${cfg.SAFE_COMBO_LEN} locked! Next: turn ${dirStr}`);
        }
      }
    }

    for (let i = 0; i < st.lockedPositions.length; i++) {
      out.ringLed[st.lockedPositions[i]] = 0.25;
    }

    const trail1 = ((st.pos - requiredDir) % 24 + 24) % 24;
    const trail2 = ((st.pos - requiredDir * 2) % 24 + 24) % 24;
    out.ringLed[trail2] = Math.max(out.ringLed[trail2], 0.15);
    out.ringLed[trail1] = Math.max(out.ringLed[trail1], 0.35);

    if (st.movedInRequiredDir && st.pos === target) {
      const progress = st.holdMs / cfg.SAFE_HOLD_MS;
      out.ringLed[st.pos] = 1.0;
      out.ringLed[(st.pos + 1) % 24] = Math.max(out.ringLed[(st.pos + 1) % 24], 0.55 * progress);
      out.ringLed[(st.pos + 23) % 24] = Math.max(out.ringLed[(st.pos + 23) % 24], 0.55 * progress);
    } else {
      out.ringLed[st.pos] = 1.0;
    }

    return { solvedNow: false, strike: false };
  }

  BombSim.createSafeState = createSafeState;
  BombSim.updateSafePuzzle = updateSafePuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
