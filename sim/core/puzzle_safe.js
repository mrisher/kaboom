// ============================================================================
// sim/core/puzzle_safe.js — Step 5: 24-LED Safe Cracker (Encoder + Circular LED)
// 3-step alternating dial combo: CW -> CCW -> CW. Hold on target for 850 ms
// to lock each tumbler; reversing direction mid-step resets current tumbler.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createSafeState(config) {
    return {
      solved: false,
      targets: config.safeTargets.slice(), // 3 numbers in 0..23
      dirs: config.safeDirs.slice(),       // [+1, -1, +1]
      step: 0,                             // 0, 1, 2
      pos: 0,                              // Current encoder position 0..23
      movedInRequiredDir: false,
      holdMs: 0,
      lockedPositions: [],
      pulsePhase: 0,
    };
  }

  function updateSafePuzzle(st, inp, out, dtMs) {
    const cfg = BombSim.GAME_CONFIG;
    const Haptic = BombSim.HapticEffect;
    const Sfx = BombSim.SoundEffect;

    out.ringLed.fill(0);
    st.pulsePhase += dtMs * 0.005;

    if (st.solved) {
      // All 24 white LEDs gently illuminated when safe is cracked
      for (let i = 0; i < 24; i++) out.ringLed[i] = 0.55;
      return { solvedNow: false, strike: false };
    }

    const requiredDir = st.dirs[st.step];
    const target = st.targets[st.step];

    if (inp.encoderDelta !== 0) {
      const delta = inp.encoderDelta;
      st.pos = ((st.pos + delta) % 24 + 24) % 24;
      st.holdMs = 0;

      // Tactile haptic detent on every click; stronger feel when passing target
      out.hapticCue = (st.pos === target) ? Haptic.BUTTON_TAP : Haptic.DETENT_TICK;
      out.soundCue = Sfx.DETENT;

      if ((delta > 0 && requiredDir > 0) || (delta < 0 && requiredDir < 0)) {
        st.movedInRequiredDir = true;
      } else {
        // Turned wrong direction — must turn in required direction again
        st.movedInRequiredDir = false;
      }
    }

    // Check hold-to-lock on target position
    if (st.movedInRequiredDir && st.pos === target) {
      st.holdMs += dtMs;
      if (st.holdMs >= cfg.SAFE_HOLD_MS) {
        st.lockedPositions.push(target);
        st.step++;
        st.holdMs = 0;
        st.movedInRequiredDir = false;

        if (st.step >= cfg.SAFE_COMBO_LEN) {
          st.solved = true;
          out.eventLog.push(`SAFE SOLVED! Combo [${st.targets.join(' → ')}] unlocked.`);
          return { solvedNow: true, strike: false };
        } else {
          out.hapticCue = Haptic.MODULE_OK;
          out.soundCue = Sfx.KEY_BEEP;
          const dirStr = st.dirs[st.step] > 0 ? 'CW' : 'CCW';
          out.eventLog.push(`Safe tumbler ${st.step}/${cfg.SAFE_COMBO_LEN} locked! Next: turn ${dirStr}`);
        }
      }
    }

    // Render 24-LED Circular Ring:
    //   - Current dial pointer = bright 1.0
    //   - Faint direction trail behind pointer showing required spin direction
    //   - Locked tumblers dimly marked so player feels progress
    for (let i = 0; i < st.lockedPositions.length; i++) {
      out.ringLed[st.lockedPositions[i]] = 0.25;
    }

    const trail1 = ((st.pos - requiredDir) % 24 + 24) % 24;
    const trail2 = ((st.pos - requiredDir * 2) % 24 + 24) % 24;
    out.ringLed[trail2] = Math.max(out.ringLed[trail2], 0.15);
    out.ringLed[trail1] = Math.max(out.ringLed[trail1], 0.35);

    // Pulse brightly while locking on target
    if (st.movedInRequiredDir && st.pos === target) {
      const progress = st.holdMs / cfg.SAFE_HOLD_MS;
      out.ringLed[st.pos] = 1.0;
      out.ringLed[(st.pos + 1) % 24] = Math.max(out.ringLed[(st.pos + 1) % 24], 0.5 * progress);
      out.ringLed[(st.pos + 23) % 24] = Math.max(out.ringLed[(st.pos + 23) % 24], 0.5 * progress);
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
