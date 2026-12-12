// ============================================================================
// firmware/cores3/src/core/game_engine.h — Master 5-Stage Bomb State Machine
// ============================================================================
#pragma once

#include <cstdint>
#include "config.h"
#include "bomb_hal.h"
#include "seed_generator.h"
#include "imu_guard.h"
#include "puzzles.h"

namespace bomb {

struct GameEngine {
  GamePhase phase = GamePhase::ARMED_CLOSED;
  StageId stage = StageId::PATCH;
  DifficultyId difficultyId = DifficultyId::NORMAL;
  BombConfig config = {};

  uint32_t remainingMs = 300000;
  uint8_t strikes = 0;
  uint32_t transitionMs = 0;
  uint32_t faultFlashMs = 0;
  int32_t lastWholeSecond = -1;
  uint32_t elapsedMs = 0;
  bool wasLidClosed = true;

  ImuGuardState imu = {};
  PatchState patch = {};
  SimonState simon = {};
  SafeState safe = {};
  MorseState morse = {};
  KeypadState keypad = {};

  void reset(uint32_t newSeed, DifficultyId newDiff);
  void jumpToStage(StageId targetStage);
  void tick(const BombInputs& inp, BombOutputs& out, uint32_t dtMs);
};

} // namespace bomb
