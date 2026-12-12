// ============================================================================
// sim/core/imu_guard.js — BMI270 "Unstable Nitroglycerine" Motion Guard
// Purely angular-velocity / jerk driven (angle-independent 0..180 deg).
// Uses DifficultyConfig thresholds!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createImuGuardState() {
    return {
      heat: 0.0,
      cooldownMs: 0,
      warningActive: false,
      strikeTriggered: false,
      oledReadable: false,
    };
  }

  function updateImuGuard(st, inp, out, diff, dtMs) {
    const cfg = BombSim.GAME_CONFIG;
    const dtS = dtMs / 1000.0;
    st.strikeTriggered = false;

    if (st.cooldownMs > 0) {
      st.cooldownMs = Math.max(0, st.cooldownMs - dtMs);
    }

    const absRate = Math.abs(inp.angularRateDegS);
    const excess = Math.max(0, absRate - diff.imuSafeRateDegS);

    if (excess > 0) {
      st.heat = Math.min(cfg.IMU_STRIKE_HEAT, st.heat + excess * diff.imuHeatGainScale * dtS);
      st.warningActive = st.heat > 45;
      if (st.heat >= cfg.IMU_STRIKE_HEAT && st.cooldownMs === 0) {
        st.strikeTriggered = true;
        st.heat = 40.0;
        st.cooldownMs = cfg.IMU_STRIKE_COOLDOWN_MS;
        out.eventLog.push(`NITRO STRIKE! (${absRate.toFixed(0)}°/s > ${diff.imuSafeRateDegS}°/s)`);
      }
    } else {
      st.heat = Math.max(0, st.heat - diff.imuHeatDecayPerS * dtS);
      st.warningActive = false;
    }

    st.oledReadable = Math.abs(inp.tiltDeg) >= cfg.OLED_PEEK_MIN_TILT_DEG && absRate <= diff.imuSafeRateDegS * 1.25;

    // Pixels 5..14 (10-LED Nitroglycerine Agitation Bar)
    const litCount = Math.ceil((st.heat / cfg.IMU_STRIKE_HEAT) * 10);
    for (let k = 0; k < 10; k++) {
      const px = 5 + k;
      if (k < litCount) {
        if (k < 4)      out.stripRgb[px] = [35, 220, 85];
        else if (k < 7) out.stripRgb[px] = [250, 190, 20];
        else            out.stripRgb[px] = [255, 40, 40];
      } else {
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
