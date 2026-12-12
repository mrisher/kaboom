// ============================================================================
// sim/core/imu_guard.js — BMI270 Tilt & Motion Guard
// Drives daisy-chained 15-LED RGB strip on Port B G8:
//   Pixels 0..4  (5-LED ZIP Stick)  = Live bubble level (center #2 = green)
//   Pixels 5..14 (10-LED Stick)     = Instability / motion heat meter (0..100%)
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createImuGuardState() {
    return {
      heat: 0.0,               // 0..100 instability meter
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
        st.heat = 40.0; // Partial reset after strike
        st.cooldownMs = cfg.IMU_STRIKE_COOLDOWN_MS;
        out.eventLog.push(`IMU STRIKE! Moved too fast (${absRate.toFixed(0)}°/s > ${cfg.IMU_SAFE_RATE_DEG_S}°/s)`);
      }
    } else {
      st.heat = Math.max(0, st.heat - cfg.IMU_HEAT_DECAY_PER_S * dtS);
      st.warningActive = false;
    }

    // Bottom OLED is readable when tilted carefully past threshold without jerking
    st.oledReadable = Math.abs(inp.tiltDeg) >= cfg.OLED_PEEK_MIN_TILT_DEG && absRate <= cfg.IMU_SAFE_RATE_DEG_S * 1.2;

    // --- Render Pixels 0..4 (5-LED Bubble Level, odd-centered at pixel 2) ---
    // Map tiltDeg (-90..+90) to 0..4
    const normTilt = Math.max(-1, Math.min(1, inp.tiltDeg / 75.0));
    const bubbleIdx = Math.round((normTilt + 1.0) * 2.0); // 0, 1, 2, 3, 4
    for (let i = 0; i < 5; i++) {
      if (i === bubbleIdx) {
        if (i === 2) {
          out.stripRgb[i] = [30, 235, 90];      // Center level = bright green
        } else if (i === 1 || i === 3) {
          out.stripRgb[i] = [250, 200, 20];     // Slight tilt = yellow
        } else {
          out.stripRgb[i] = st.oledReadable
            ? [40, 190, 255]                    // Careful deep peek = cyan!
            : [255, 70, 30];                    // Extreme tilt = orange/red
        }
      } else {
        out.stripRgb[i] = (i === 2) ? [6, 26, 10] : [8, 8, 12];
      }
    }

    // --- Render Pixels 5..14 (10-LED Instability Heat Bar) ---
    const litCount = Math.ceil((st.heat / cfg.IMU_STRIKE_HEAT) * 10);
    for (let k = 0; k < 10; k++) {
      const px = 5 + k;
      if (k < litCount) {
        if (k < 4)      out.stripRgb[px] = [35, 220, 85];   // Green
        else if (k < 7) out.stripRgb[px] = [250, 190, 20];  // Yellow
        else            out.stripRgb[px] = [255, 45, 45];   // Red danger!
      } else {
        out.stripRgb[px] = [10, 10, 14];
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
