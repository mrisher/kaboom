// ============================================================================
// firmware/cores3/src/main.cpp — M5Stack CoreS3 50 Hz Bomb Entry Point
// ============================================================================
#include <Arduino.h>
#include "core/game_engine.h"
#include "hal/cores3_hal.h"

static bomb::GameEngine engine;
static bomb::CoreS3HAL hal;
static bomb::BombInputs inp;
static bomb::BombOutputs out;
static uint32_t lastTickMs = 0;

static void handleSerialDebug() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  line.toUpperCase();

  if (line == "SCAN") {
    hal.runI2cScan();
  } else if (line == "CAL") {
    hal.calibrateGyroBias();
  } else if (line.startsWith("DIFF ")) {
    int d = line.substring(5).toInt();
    engine.reset(engine.config.seed, static_cast<bomb::DifficultyId>(constrain(d, 0, 2)));
    Serial.printf("[DBG] Difficulty -> %s\n", engine.config.difficulty.name);
  } else if (line.startsWith("STAGE ")) {
    int s = line.substring(6).toInt();
    engine.jumpToStage(static_cast<bomb::StageId>(constrain(s, 0, 4)));
    Serial.printf("[DBG] Jumped to stage %d\n", s);
  } else if (line == "STATUS") {
    Serial.printf("[DBG] Phase=%u Stage=%u Strikes=%u/%u Model=%s Seed=0x%08X\n",
      static_cast<unsigned>(engine.phase),
      static_cast<unsigned>(engine.stage),
      engine.strikes,
      engine.config.difficulty.maxStrikes,
      engine.config.modelLot,
      static_cast<unsigned>(engine.config.seed));
  }
}

void setup() {
  hal.begin();
  // Seed from ESP32 hardware TRNG (`esp_random()`) on boot!
  engine.reset(esp_random(), bomb::DifficultyId::NORMAL);
  lastTickMs = millis();
  Serial.printf("[BOOT] MK-S3 Ready | Model=%s | Diff=%s | Seed=0x%08X\n",
    engine.config.modelLot,
    engine.config.difficulty.name,
    static_cast<unsigned>(engine.config.seed));
}

void loop() {
  handleSerialDebug();

  const uint32_t now = millis();
  if (now - lastTickMs >= bomb::TICK_MS) {
    lastTickMs += bomb::TICK_MS;
    hal.sampleInputs(inp, bomb::TICK_MS);
    engine.tick(inp, out, bomb::TICK_MS);
    inp.clearEdges();
    hal.applyOutputs(out);
  }
}
