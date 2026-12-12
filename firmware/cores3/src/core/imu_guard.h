// ============================================================================
// firmware/cores3/src/core/imu_guard.h — Nitroglycerine Motion Guard
// ============================================================================
#pragma once

#include <cstdint>
#include "config.h"
#include "bomb_hal.h"

namespace bomb {

struct ImuGuardState {
  float heat = 0.0f;
  uint32_t cooldownMs = 0;
  bool warningActive = false;
  bool strikeTriggered = false;
  bool oledReadable = false;
};

bool updateImuGuard(ImuGuardState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs);

} // namespace bomb
