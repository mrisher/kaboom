// ============================================================================
// firmware/cores3/src/core/imu_guard.cpp
// ============================================================================
#include "imu_guard.h"
#include <cmath>

namespace bomb {

bool updateImuGuard(ImuGuardState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs) {
  const float dtS = static_cast<float>(dtMs) / 1000.0f;
  st.strikeTriggered = false;

  if (st.cooldownMs > 0) {
    st.cooldownMs = (st.cooldownMs > dtMs) ? (st.cooldownMs - dtMs) : 0;
  }

  const float absRate = std::fabs(inp.angularRateDegS);
  const float excess = (absRate > diff.imuSafeRateDegS) ? (absRate - diff.imuSafeRateDegS) : 0.0f;

  if (excess > 0.0f) {
    st.heat += excess * diff.imuHeatGainScale * dtS;
    if (st.heat > IMU_STRIKE_HEAT) st.heat = IMU_STRIKE_HEAT;
    st.warningActive = st.heat > 45.0f;
    if (st.heat >= IMU_STRIKE_HEAT && st.cooldownMs == 0) {
      st.strikeTriggered = true;
      st.heat = 40.0f;
      st.cooldownMs = IMU_STRIKE_COOLDOWN_MS;
    }
  } else {
    st.heat -= diff.imuHeatDecayPerS * dtS;
    if (st.heat < 0.0f) st.heat = 0.0f;
    st.warningActive = false;
  }

  st.oledReadable = (std::fabs(inp.tiltDeg) >= OLED_PEEK_MIN_TILT_DEG) &&
                    (absRate <= diff.imuSafeRateDegS * 1.25f);

  const int litCount = static_cast<int>(std::ceil((st.heat / IMU_STRIKE_HEAT) * 10.0f));
  for (int k = 0; k < 10; ++k) {
    const int px = 5 + k;
    if (k < litCount) {
      if (k < 4)      out.stripRgb[px] = {  35, 220, 85 };
      else if (k < 7) out.stripRgb[px] = { 250, 190, 20 };
      else            out.stripRgb[px] = { 255,  40, 40 };
    } else {
      out.stripRgb[px] = (k == 0 && litCount == 0) ? Rgb{ 12, 42, 18 } : Rgb{ 10, 10, 14 };
    }
  }

  return st.strikeTriggered;
}

} // namespace bomb
