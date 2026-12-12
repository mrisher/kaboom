// ============================================================================
// sim/core/imu_guard.js — BMI270 "Unstable Nitroglycerine" Motion Guard
// Purely angular-velocity / jerk driven (completely angle-independent!).
// Players can tilt or flip the box 180° to inspect the bottom OLED safely
// as long as they move smoothly (< 45 deg/s).
//
// Drives Pixels 5..14 (10-LED Grove Stick) as the Nitroglycerine Agitation bar.
// (Pixels 0..4 on the 5-LED ZIP Stick show the 5 puzzle modules' solve status.)
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createImuGuardState() {
    return {
      heat: 0.0,               // 0..100 nitroglycerine agitation level
      cooldownMs: 0,           // Post-strike grace period
      warningActive: false,
      strikeTriggered: false,
      oledReadable: false,
    };
  }

  function updateImuGuard(st, inp, out, dtMs) {
    const cfg = BombSim.GAME_CONFIG;
    const dtS = dtMs / 1000.0;
    st.strikeTriggered = false;

    if (st.cooldownMs > 0) {
      st.cooldownMs = Math.max(0, st.cooldownMs - dtMs);
    }

    const absRate = Math.abs(inp.angularRateDegS);
    const excess = Math.max(0, absRate - cfg.IMU_SAFE_RATE_DEG_S);

    if (excess > 0) {
      st.heat = Math.min(cfg.IMU_STRIKE_HEAT, st.heat + excess * cfg.IMU_HEAT_GAIN_SCALE * dtS);
      st.warningActive = st.heat > 45;
      if (st.heat >= cfg.IMU_STRIKE_HEAT && st.cooldownMs === 0) {
        st.strikeTriggered = true;
        st.heat = 40.0; // Partial settle after strike
        st.cooldownMs = cfg.IMU_STRIKE_COOLDOWN_MS;
        out.eventLog.push(`NITRO STRIKE! Moved too fast (${absRate.toFixed(0)}°/s > ${cfg.IMU_SAFE_RATE_DEG_S}°/s)`);
      }
    } else {
      st.heat = Math.max(0, st.heat - cfg.IMU_HEAT_DECAY_PER_S * dtS);
      st.warningActive = false;
    }

    // Bottom OLED is readable whenever box is tilted/flipped past threshold (>= 50 deg)
    // and held steady enough to read (any angle up to 180° is safe if moved slowly!)
    st.oledReadable = Math.abs(inp.tiltDeg) >= cfg.OLED_PEEK_MIN_TILT_DEG && absRate <= cfg.IMU_SAFE_RATE_DEG_S * 1.25;

    // --- Render Pixels 5..14 (10-LED Nitroglycerine Agitation Bar) ---
    const litCount = Math.ceil((st.heat / cfg.IMU_STRIKE_HEAT) * 10);
    for (let k = 0; k < 10; k++) {
      const px = 5 + k;
      if (k < litCount) {
        if (k < 4)      out.stripRgb[px] = [35, 220, 85];   // Calm green
        else if (k < 7) out.stripRgb[px] = [250, 190, 20];  // Agitated yellow
        else            out.stripRgb[px] = [255, 40, 40];   // Critical red!
      } else {
        // Subtle dim idle glow on LED 0 so player sees nitro sensor is live
        out.stripRgb[px] = (k === 0 && litCount === 0) ? [12, 42, 18] : [10, 10, 14];
      }
    }

    return st.strikeTriggered;
  }

  BombSim.createImuGuardState = createImuGuardState;
  BombSim.updateImuGuard = updateImuGuard;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
