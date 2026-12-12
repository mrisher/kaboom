// ============================================================================
// firmware/cores3/src/core/seed_generator.h
// Deterministic BombConfig generator shared identically by CoreS3, Cardputer
// Adv (over 4-byte ESP-NOW seed), and HTML simulator.
// ============================================================================
#pragma once

#include <cstdint>
#include "config.h"
#include "bomb_hal.h"

namespace bomb {

struct PatchConfig {
  uint8_t probeCol;
  PatchBridge probeBridge;
  uint8_t readingId;
  const char* readingCode;
  bool errata1ProbeShift;
  bool errata2ReverseLeave;
  bool mustLeaveProbe;
  PatchBridge shuntBridge;
};

struct MorseConfig {
  MorseWordDef grid[9];
  uint8_t beaconIdx;
  const char* beaconWord;
  MorseColorDef beaconColor;
  uint8_t shiftDist;
  uint8_t targetIdx;
  const char* targetWord;
  const char* targetReply;
  const char* targetPattern;
  const char* targetRawDots;
};

struct StroopRoundConfig {
  uint8_t wordColorId;
  const char* wordText;
  uint8_t inkColorId;
  StroopBox boxes[4];
};

struct BombConfig {
  uint32_t seed;
  DifficultyConfig difficulty;
  uint8_t seriesNum;
  uint8_t lotNum;
  char modelLot[12];
  uint8_t featureMask;
  uint32_t barcodeBits;

  PatchConfig patch;

  uint8_t simonGlyphId;
  uint8_t simonSequence[5];
  uint8_t simonSeqLen;

  SafeWordDef safeSteps[3];
  uint8_t safeStepCount;

  MorseConfig morse;

  StroopRoundConfig stroopRounds[5];
  uint8_t stroopRoundCount;
};

inline bool sameBridge(PatchBridge a, PatchBridge b) {
  return (a.fromPin == b.fromPin && a.toPin == b.toPin) ||
         (a.fromPin == b.toPin   && a.toPin == b.fromPin);
}

inline bool bridgeUsesAnyPin(PatchBridge br, int8_t pinA, int8_t pinB) {
  return br.fromPin == pinA || br.fromPin == pinB ||
         br.toPin   == pinA || br.toPin   == pinB;
}

BombConfig generateBombConfig(uint32_t seed, DifficultyId difficultyId);

} // namespace bomb
