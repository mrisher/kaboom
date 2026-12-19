// ============================================================================
// firmware/cores3/src/main.cpp — M5Stack CoreS3 50 Hz Bomb Entry Point
// ============================================================================
#include <Arduino.h>
#include "core/puzzles.h"
#include "hal/cores3_hal.h"

static bomb::GameEngine engine;
static bomb::CoreS3HAL hal;
static bomb::BombInputs inp;
static bomb::BombOutputs out;
static uint32_t lastTickMs = 0;
static bool diagMode = false;

static void printHelp() {
  Serial.println("\n=== VH96 HARDWARE BRING-UP & CALIBRATION COMMANDS (115200 baud) ===");
  Serial.println("  DIAG              Enter live hardware bring-up dashboard (also hold screen at boot)");
  Serial.println("  EXIT              Exit DIAG mode and resume normal bomb game");
  Serial.println("  SCAN              Scan Port A I2C bus & auto-init newly plugged devices");
  Serial.println("  SETIO2            Reprogram lone EXT.IO2 on 0x45 -> 0x46 (plug ONLY #2!)");
  Serial.println("  RING0             Blink LED #0 on 24-LED Ring (mark 12 o'clock w/ Sharpie!)");
  Serial.println("  RING <0..23>      Light single LED index on 24-LED Ring (or RING OFF)");
  Serial.println("  RINGSTEP          Sweep 24-LED Ring 0..23 clockwise");
  Serial.println("  LED R|G|B|CHASE|OFF  Test 5-LED -> 10-LED daisy chain & RGB/GRB color order");
  Serial.println("  CLK <1234>        Write 4 digits + colon to TM1637 4-Digit Clock");
  Serial.println("  MORSE R|G|B|W|OFF Test 8mm P9813 RGB LED & Morse TX keycap RGB LED");
  Serial.println("  OLED              Draw border + crosshair alignment pattern on bottom 0.96\" OLED");
  Serial.println("  BUZZ [wf]         Fire DRV2605L haptic (default 16=strike, 1=click; watch GYRO)");
  Serial.println("  WAV [A..Z|!|~]    Play NATO WAV from LittleFS flash (default 'A')");
  Serial.println("  CAL               Re-zero BMI270 gyro bias & reset peak gyro readout");
  Serial.println("  STATUS / DIFF 0..2 / STAGE 0..5   Normal game debug commands");
  Serial.println("===================================================================\n");
}

static void ensureDiag() {
  if (!diagMode) {
    diagMode = true;
    hal.diagEnter();
  }
}

static void handleSerialDebug() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  line.toUpperCase();
  if (line.length() == 0) return;

  if (line == "HELP" || line == "?") {
    printHelp();
  } else if (line == "DIAG") {
    diagMode = true;
    hal.diagEnter();
    Serial.println("[DIAG] Entered Hardware Bring-Up Mode (game paused). Type EXIT to resume.");
  } else if (line == "EXIT") {
    diagMode = false;
    engine.reset(esp_random(), static_cast<bomb::DifficultyId>(engine.config.difficulty.id));
    Serial.println("[DIAG] Exited DIAG mode -> normal bomb game resumed.");
  } else if (line == "SCAN") {
    hal.runI2cScan();
  } else if (line == "SETIO2") {
    ensureDiag();
    hal.reprogramExtIo2To0x46();
  } else if (line == "CAL") {
    hal.calibrateGyroBias();
    hal.diagResetPeak();
  } else if (line == "RING0") {
    ensureDiag();
    hal.diagSetRingMode(1, 0);
  } else if (line == "RINGSTEP") {
    ensureDiag();
    hal.diagSetRingMode(3, 0);
  } else if (line == "RINGOFF" || line == "RING OFF") {
    ensureDiag();
    hal.diagSetRingMode(0, 0);
  } else if (line.startsWith("RING ")) {
    ensureDiag();
    hal.diagSetRingMode(2, static_cast<int8_t>(line.substring(5).toInt()));
  } else if (line == "LEDTEST" || line == "LED CHASE") {
    ensureDiag();
    hal.diagSetLedMode(4);
  } else if (line == "LED R" || line == "LED RED") {
    ensureDiag();
    hal.diagSetLedMode(1);
  } else if (line == "LED G" || line == "LED GREEN") {
    ensureDiag();
    hal.diagSetLedMode(2);
  } else if (line == "LED B" || line == "LED BLUE") {
    ensureDiag();
    hal.diagSetLedMode(3);
  } else if (line == "LED OFF" || line == "LEDOFF") {
    ensureDiag();
    hal.diagSetLedMode(0);
  } else if (line == "CLKTEST") {
    ensureDiag();
    hal.diagSetClock("1234", true);
  } else if (line.startsWith("CLK ")) {
    ensureDiag();
    String digits = line.substring(4);
    digits.trim();
    char buf[5] = "    ";
    for (int i = 0; i < 4 && i < static_cast<int>(digits.length()); ++i) buf[i] = digits[i];
    hal.diagSetClock(buf, true);
  } else if (line == "MORSE R" || line == "MORSE RED") {
    ensureDiag();
    hal.diagSetMorseRgb(255, 0, 0);
  } else if (line == "MORSE G" || line == "MORSE GREEN") {
    ensureDiag();
    hal.diagSetMorseRgb(0, 255, 0);
  } else if (line == "MORSE B" || line == "MORSE BLUE") {
    ensureDiag();
    hal.diagSetMorseRgb(0, 0, 255);
  } else if (line == "MORSE W" || line == "MORSE WHITE") {
    ensureDiag();
    hal.diagSetMorseRgb(200, 200, 200);
  } else if (line == "MORSE OFF") {
    ensureDiag();
    hal.diagSetMorseRgb(0, 0, 0);
  } else if (line == "OLED" || line == "OLEDTEST") {
    ensureDiag();
    hal.diagTestOled();
  } else if (line == "BUZZTEST") {
    ensureDiag();
    hal.diagBuzzTest();
  } else if (line == "BUZZ") {
    ensureDiag();
    hal.diagBuzz(16);
  } else if (line.startsWith("BUZZ ")) {
    ensureDiag();
    hal.diagBuzz(static_cast<uint8_t>(constrain(line.substring(5).toInt(), 1, 123)));
  } else if (line == "WAV" || line == "WAVTEST") {
    ensureDiag();
    hal.diagPlayWav('A');
  } else if (line.startsWith("WAV ")) {
    ensureDiag();
    String arg = line.substring(4);
    arg.trim();
    if (arg.length() > 0) hal.diagPlayWav(arg[0]);
  } else if (line.startsWith("DIFF ")) {
    int d = line.substring(5).toInt();
    engine.reset(engine.config.seed, static_cast<bomb::DifficultyId>(constrain(d, 0, 2)));
    Serial.printf("[DBG] Difficulty -> %s\n", engine.config.difficulty.name);
  } else if (line.startsWith("STAGE ")) {
    int s = line.substring(6).toInt();
    engine.jumpToStage(static_cast<bomb::StageId>(constrain(s, 0, 5)));
    Serial.printf("[DBG] Jumped to stage %d\n", s);
  } else if (line == "STATUS") {
    Serial.printf("[DBG] Mode=%s Phase=%u Stage=%u Strikes=%u/%u Model=%s Seed=0x%08X\n",
      diagMode ? "DIAG" : "GAME",
      static_cast<unsigned>(engine.phase),
      static_cast<unsigned>(engine.stage),
      engine.strikes,
      engine.config.difficulty.maxStrikes,
      engine.config.modelLot,
      static_cast<unsigned>(engine.config.seed));
  } else {
    Serial.printf("[DBG] Unknown cmd '%s' — type HELP\n", line.c_str());
  }
}

void setup() {
  hal.begin();
  // Seed from ESP32 hardware TRNG (`esp_random()`) on boot!
  engine.reset(esp_random(), bomb::DifficultyId::NORMAL);
  lastTickMs = millis();

  // Hold finger on CoreS3 touchscreen during boot to jump straight into DIAG mode!
  M5.update();
  if (M5.Touch.getDetail().isPressed()) {
    diagMode = true;
    hal.diagEnter();
  }

  Serial.printf("[BOOT] VH96 Ready | Mode=%s | Model=%s | Diff=%s | Seed=0x%08X\n",
    diagMode ? "DIAG" : "GAME",
    engine.config.modelLot,
    engine.config.difficulty.name,
    static_cast<unsigned>(engine.config.seed));
  printHelp();
}

void loop() {
  handleSerialDebug();

  const uint32_t now = millis();
  if (now - lastTickMs >= bomb::TICK_MS) {
    lastTickMs += bomb::TICK_MS;
    if (diagMode) {
      hal.diagTick(bomb::TICK_MS);
    } else {
      hal.sampleInputs(inp, bomb::TICK_MS);
      engine.tick(inp, out, bomb::TICK_MS);
      inp.clearEdges();
      hal.applyOutputs(out);
    }
  }
}
