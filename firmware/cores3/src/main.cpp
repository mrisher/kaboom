// ============================================================================
// firmware/cores3/src/main.cpp — M5Stack CoreS3 50 Hz Bomb Entry Point
// ============================================================================
#include <Arduino.h>
#include "core/puzzles.h"
#include "hal/cores3_hal.h"
#include "hal/cam_diag.h"

static bomb::GameEngine engine;
static bomb::CoreS3HAL hal;
static bomb::CamDiag camDiag;
static bomb::BombInputs inp;
static bomb::BombOutputs out;
static uint32_t lastTickMs = 0;
static bool diagMode = false;
static bool camDiagMode = false;
static bool prevGameTouch = false;

// Secret 3-digit keypad admin codes (work anytime in normal mode, zero Voice PIN collisions!)
//   000 -> Enter DIAG mode
//   911 -> Restart (fresh seed, keep difficulty)
//   111 -> Switch to TUTORIAL & restart
//   222 -> Switch to NORMAL & restart
//   333 -> Switch to HARD & restart
static char adminKeyBuf[3] = { 0, 0, 0 };
static uint32_t lastAdminKeyMs = 0;
constexpr uint32_t ADMIN_KEY_TIMEOUT_MS = 4000;

static uint32_t makeFreshSeed() {
  uint32_t s = esp_random();
  s ^= static_cast<uint32_t>(esp_timer_get_time());
  s ^= static_cast<uint32_t>(micros()) * 0x9e3779b9u;
  s ^= static_cast<uint32_t>(millis()) * 0x85ebca6bu;
  s ^= s >> 16; s *= 0x85ebca6bu;
  s ^= s >> 13; s *= 0xc2b2ae35u;
  s ^= s >> 16;
  return s ? s : 0x13579bdfu;
}

static bool checkKeypadAdminCode(char key, uint32_t nowMs, bool allowOnly911 = false) {
  if (key == 0) return false;
  if (lastAdminKeyMs != 0 && (nowMs - lastAdminKeyMs) > ADMIN_KEY_TIMEOUT_MS) {
    adminKeyBuf[0] = adminKeyBuf[1] = adminKeyBuf[2] = 0;
  }
  lastAdminKeyMs = nowMs;
  adminKeyBuf[0] = adminKeyBuf[1];
  adminKeyBuf[1] = adminKeyBuf[2];
  adminKeyBuf[2] = key;

  const bool is000 = !allowOnly911 && (adminKeyBuf[0] == '0' && adminKeyBuf[1] == '0' && adminKeyBuf[2] == '0');
  const bool is911 = (adminKeyBuf[0] == '9' && adminKeyBuf[1] == '1' && adminKeyBuf[2] == '1');
  const bool is111 = !allowOnly911 && (adminKeyBuf[0] == '1' && adminKeyBuf[1] == '1' && adminKeyBuf[2] == '1');
  const bool is222 = !allowOnly911 && (adminKeyBuf[0] == '2' && adminKeyBuf[1] == '2' && adminKeyBuf[2] == '2');
  const bool is333 = !allowOnly911 && (adminKeyBuf[0] == '3' && adminKeyBuf[1] == '3' && adminKeyBuf[2] == '3');
  if (!is000 && !is911 && !is111 && !is222 && !is333) return false;

  adminKeyBuf[0] = adminKeyBuf[1] = adminKeyBuf[2] = 0;
  if (is000) {
    diagMode = true;
    M5.Speaker.tone(1200, 60);
    hal.diagEnter();
    lastTickMs = millis();
    Serial.println("[DIAG] Entered via keypad code 000!");
    return true;
  }
  bomb::DifficultyId newDiff = static_cast<bomb::DifficultyId>(engine.config.difficulty.id);
  const char* msg = "RESTARTING";
  uint16_t toneHz = 880;
  if (is111)      { newDiff = bomb::DifficultyId::TUTORIAL; msg = "DIFF: TUTORIAL"; toneHz = 660; }
  else if (is222) { newDiff = bomb::DifficultyId::NORMAL; msg = "DIFF: NORMAL"; toneHz = 880; }
  else if (is333) { newDiff = bomb::DifficultyId::HARD;   msg = "DIFF: HARD";   toneHz = 1100; }

  engine.reset(makeFreshSeed(), newDiff);
  hal.forceDisplayRedraw();
  M5.Speaker.tone(toneHz, 90);
  M5.Display.fillScreen(0x0041);
  M5.Display.setTextDatum(MC_DATUM);
  M5.Display.setTextColor(0xFD02);
  M5.Display.setTextSize(2.6);
  M5.Display.drawString(msg, 160, 120);
  delay(350);
  lastTickMs = millis();
  Serial.printf("[ADMIN] Keypad code -> %s (Seed=0x%08X)\n", msg, static_cast<unsigned>(engine.config.seed));
  return true;
}

static void printHelp() {
  Serial.println("\n=== VH96 HARDWARE BRING-UP & CALIBRATION COMMANDS (115200 baud) ===");
  Serial.println("  DIAG              Enter live hardware bring-up dashboard (also hold screen at boot)");
  Serial.println("  CAMDIAG           Launch live GC0308 camera + retinal scan reticle test");
  Serial.println("  EXIT              Exit DIAG/CAMDIAG mode and resume normal bomb game");
  Serial.println("  SCAN              Scan Port A I2C bus & auto-init newly plugged devices");
  Serial.println("  C6DIAG            Run full end-to-end test of ESP32-C6 daughterboard (0x30)");
  Serial.println("  SETIO2            Reprogram lone EXT.IO2 on 0x45 -> 0x46 (plug ONLY #2!)");
  Serial.println("  RING0             Blink LED #0 on 24-LED Ring (mark 12 o'clock w/ Sharpie!)");
  Serial.println("  RING <0..23>      Light single LED index on 24-LED Ring (or RING OFF)");
  Serial.println("  RINGSTEP          Sweep 24-LED Ring 0..23 clockwise");
  Serial.println("  LED R|G|B|CHASE|OFF  Test 5-LED -> 10-LED daisy chain & RGB/GRB color order");
  Serial.println("  CLK <1234>        Write 4 digits + colon to TM1637 4-Digit Clock");
  Serial.println("  MORSE R|G|B|W|OFF Test 8mm P9813 RGB LED & Morse TX keycap RGB LED");
  Serial.println("  OLED              Draw border + crosshair alignment pattern on bottom 0.96\" OLED");
  Serial.println("  BUZZ [wf]         Fire DRV2605L haptic (default 16=strike, 1=click; watch GYRO)");
  Serial.println("  WAV [A..Z|0..9|!|~] Play NATO/digit WAV from LittleFS flash (default 'A')");
  Serial.println("  CAL               Re-zero BMI270 gyro + upright tilt & reset peak gyro");
  Serial.println("  KEYRESET          Power-cycle Port A 5V rail to re-zero 12-key capacitive keypad");
  Serial.println("  BAT / STATUS      Print battery level/voltage/charging + game status");
  Serial.println("  DIFF 0..2 / STAGE <name|0..8>  Jump to PATCH|SIMON|SAFE|LAB|MORSE|SLIDERS|STROOP|VOICE|HIERO");
  Serial.println("  ORDER             Print the current randomized stage sequence");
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
    if (camDiagMode) { camDiag.end(); camDiagMode = false; }
    diagMode = true;
    hal.diagEnter();
    Serial.println("[DIAG] Entered Hardware Bring-Up Mode (game paused). Type EXIT to resume.");
  } else if (line == "CAMDIAG" || line == "CAM") {
    diagMode = false;
    camDiagMode = true;
    camDiag.begin();
    Serial.println("[CAMDIAG] Live camera diagnostic active. Commands: M=mirror | S=scan | EXIT=resume.");
  } else if (camDiagMode && (line == "M" || line == "MIRROR")) {
    camDiag.toggleMirror();
  } else if (camDiagMode && (line == "B" || line == "SWAP")) {
    camDiag.toggleSwapBytes();
  } else if (camDiagMode && (line == "S" || line == "SCAN")) {
    camDiag.triggerForceScan();
  } else if (line == "EXIT" || line == "CAMOFF") {
    if (camDiagMode) { camDiag.end(); camDiagMode = false; }
    diagMode = false;
    hal.flushKeypadQueue();
    engine.reset(makeFreshSeed(), static_cast<bomb::DifficultyId>(engine.config.difficulty.id));
    Serial.println("[DIAG] Exited diagnostic mode -> normal bomb game resumed.");
  } else if (line == "SCAN") {
    hal.runI2cScan();
  } else if (line == "SETIO2") {
    ensureDiag();
    hal.reprogramExtIo2To0x46();
  } else if (line == "CAL") {
    hal.calibrateGyroBias();
    hal.diagResetPeak();
  } else if (line == "KEYRESET" || line == "BUSRESET") {
    hal.powerCyclePortA();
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
  } else if (line == "C6DIAG" || line == "C6TEST" || line == "C6") {
    ensureDiag();
    hal.diagTestC6Bridge();
  } else if (line == "CLKTESTB") {
    ensureDiag();
    hal.diagTestClockPortB();
  } else if (line == "ENCTESTB") {
    ensureDiag();
    hal.diagTestEncoderPortB();
  } else if (line == "ENC" || line == "EXTIO") {
    ensureDiag();
    hal.diagDumpExtIo();
  } else if (line == "BUZZMAX") {
    ensureDiag();
    hal.diagBuzzMax();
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
  } else if (line == "ORDER") {
    static constexpr const char* SNAMES[9] = { "PATCH", "SIMON", "SAFE", "LAB", "MORSE", "SLIDERS", "STROOP", "VOICE", "HIERO" };
    Serial.print("[DBG] Stage order: ");
    for (uint8_t i = 0; i < engine.stageCount; ++i) {
      if (i > 0) Serial.print(" -> ");
      const uint8_t id = static_cast<uint8_t>(engine.stageOrder[i]);
      if (i == engine.stageIdx) Serial.print("[");
      Serial.print(id < 9 ? SNAMES[id] : "?");
      if (i == engine.stageIdx) Serial.print("]");
    }
    Serial.println();
  } else if (line.startsWith("STAGE ")) {
    String arg = line.substring(6);
    arg.trim();
    int s = -1;
    if      (arg == "PATCH" || arg == "BUS")                            s = 0;
    else if (arg == "SIMON")                                            s = 1;
    else if (arg == "SAFE" || arg == "DIAL" || arg == "ROTARY")         s = 2;
    else if (arg == "LAB" || arg == "LABYRINTH" || arg == "MAZE")       s = 3;
    else if (arg == "MORSE" || arg == "RF")                             s = 4;
    else if (arg == "SLIDER" || arg == "SLIDERS" || arg == "BRAKE")     s = 5;
    else if (arg == "KEYPAD" || arg == "STROOP")                        s = 6;
    else if (arg == "VOICE" || arg == "PIN" || arg == "RADIO")          s = 7;
    else if (arg == "HIERO" || arg == "EGYPT" || arg == "CARTOUCHE")    s = 8;
    else if (arg.length() > 0 && isDigit(arg[0]))                       s = constrain(arg.toInt(), 0, 8);
    if (s >= 0) {
      static constexpr const char* SNAMES[9] = { "PATCH", "SIMON", "SAFE", "LAB", "MORSE", "SLIDERS", "STROOP", "VOICE", "HIERO" };
      if (camDiagMode) {
        camDiag.end();
        camDiagMode = false;
        hal.flushKeypadQueue();
        lastTickMs = millis();
        Serial.println("[CAMDIAG] Exited CAMDIAG via STAGE command.");
      }
      if (diagMode) {
        diagMode = false;
        hal.flushKeypadQueue();
        lastTickMs = millis();
        Serial.println("[DIAG] Exited DIAG via STAGE command.");
      }
      engine.jumpToStage(static_cast<bomb::StageId>(s));
      hal.forceDisplayRedraw();
      Serial.printf("[DBG] Jumped to stage %d (%s)\n", s, SNAMES[s]);
    } else {
      Serial.println("[DBG] Unknown stage! Use: PATCH|SIMON|SAFE|LAB|MORSE|SLIDERS|STROOP|VOICE|HIERO or 0..8");
    }
  } else if (line == "STATUS" || line == "BAT") {
    const int32_t batLvl = M5.Power.getBatteryLevel();
    const int16_t batMv  = M5.Power.getBatteryVoltage();
    const auto    chg    = M5.Power.isCharging();
    const char*   chgStr = (chg == m5::Power_Class::is_charging) ? "CHARGING"
                         : (chg == m5::Power_Class::is_discharging ? "DISCHARGING" : "UNKNOWN");
    Serial.printf("[DBG] Mode=%s Phase=%u Stage=%u Strikes=%u/%u Model=%s Seed=0x%08X | Bat=%ld%% %dmV (%.2fV) %s\n",
      diagMode ? "DIAG" : "GAME",
      static_cast<unsigned>(engine.phase),
      static_cast<unsigned>(engine.stage),
      engine.strikes,
      engine.config.difficulty.maxStrikes,
      engine.config.modelLot,
      static_cast<unsigned>(engine.config.seed),
      static_cast<long>(batLvl),
      static_cast<int>(batMv),
      static_cast<float>(batMv) / 1000.0f,
      chgStr);
  } else {
    Serial.printf("[DBG] Unknown cmd '%s' — type HELP\n", line.c_str());
  }
  // Reset tick baseline so blocking debug/diag commands never cause a time jump
  lastTickMs = millis();
}

void setup() {
  hal.begin();
  // Skip Stage 1 (PATCH) automatically while FH206 jumper matrix hardware is not wired
  engine.skipPatchStage = !hal.hasPatchMatrix();
  // Default boot difficulty is TUTORIAL (can override on boot screen, keypad 111/222/333, or serial DIFF)
  bomb::DifficultyId selectedDiff = bomb::DifficultyId::TUTORIAL;

  // Stay dark until the lid is opened (reed switch released)
  if (hal.isLidClosed()) {
    hal.setSimonButtonLeds(false, false, false);
    M5.Display.fillScreen(0x0000);
    Serial.println("[BOOT] Lid closed - waiting for lid to open (reed release)...");
    uint8_t openStreak = 0;
    while (openStreak < 3) {
      handleSerialDebug();
      if (diagMode || camDiagMode) break;
      delay(25);
      if (!hal.isLidClosed()) openStreak++;
      else openStreak = 0;
    }
    if (!diagMode && !camDiagMode) {
      Serial.println("[BOOT] Lid opened - starting boot screen & authorization.");
    }
  }

  // Post-boot Difficulty & DIAG selector (3.0s countdown, defaults to TUTORIAL if untouched)
  auto drawBootScreen = [&](bomb::DifficultyId sel) {
    M5.Display.fillScreen(0x0041);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.setTextColor(0xFD02);
    M5.Display.setTextSize(2.4);
    M5.Display.drawString("VH96 READY", 160, 30);

    // Top-center DIAG button
    M5.Display.fillRoundRect(90, 56, 140, 34, 5, 0x0861);
    M5.Display.drawRoundRect(90, 56, 140, 34, 5, 0x3DFF);
    M5.Display.setTextColor(0x3DFF);
    M5.Display.setTextSize(1.8);
    M5.Display.drawString("DIAG", 160, 73);

    // 3x Difficulty buttons (TUTORIAL / NORMAL / HARD)
    static constexpr const char* LABELS[3] = { "TUTORIAL", "NORMAL", "HARD" };
    static constexpr uint16_t COLORS[3]    = { 0x25E8, 0xFD02, 0xF228 };
    for (int i = 0; i < 3; ++i) {
      const int bx = 14 + i * 100;
      const bool active = (static_cast<int>(sel) == i);
      M5.Display.fillRoundRect(bx, 110, 92, 62, 6, active ? COLORS[i] : 0x0861);
      M5.Display.drawRoundRect(bx, 110, 92, 62, 6, COLORS[i]);
      M5.Display.setTextColor(active ? 0x0000 : COLORS[i]);
      M5.Display.setTextSize(1.8);
      M5.Display.drawString(LABELS[i], bx + 46, 141);
    }

    M5.Display.drawRect(24, 196, 272, 14, 0x3DFF);
  };

  if (!diagMode && !camDiagMode) {
    drawBootScreen(selectedDiff);
  }

  uint32_t bootWinStart = millis();
  uint32_t bootWinMs = 3000;
  bool prevBootTouch = false;
  while (!diagMode && !camDiagMode && (millis() - bootWinStart) < bootWinMs) {
    handleSerialDebug();
    if (diagMode || camDiagMode) break;
    M5.update();
    const auto td = M5.Touch.getDetail();
    const bool touched = td.isPressed();
    if (touched && !prevBootTouch) {
      const int tx = td.x;
      const int ty = td.y;
      if (ty >= 48 && ty <= 98 && tx >= 80 && tx <= 240) {
        diagMode = true;
        M5.Speaker.tone(1200, 50);
        hal.diagEnter();
        break;
      } else if (ty >= 104 && ty <= 180) {
        int idx = -1;
        if (tx >= 8 && tx <= 110)        idx = 0;
        else if (tx >= 111 && tx <= 210) idx = 1;
        else if (tx >= 211 && tx <= 312) idx = 2;
        if (idx >= 0) {
          selectedDiff = static_cast<bomb::DifficultyId>(idx);
          static constexpr uint16_t TONES[3] = { 660, 880, 1100 };
          M5.Speaker.tone(TONES[idx], 60);
          drawBootScreen(selectedDiff);
          bootWinStart = millis();
          bootWinMs = 1200; // Brief confirmation pause, then launch
        }
      }
    }
    prevBootTouch = touched;

    const uint32_t elapsed = millis() - bootWinStart;
    const int barW = (elapsed >= bootWinMs) ? 0 : static_cast<int>(268u - (268u * elapsed) / bootWinMs);
    M5.Display.fillRect(26, 198, 268, 10, 0x0041);
    if (barW > 0) M5.Display.fillRect(26, 198, barW, 10, 0x4EF0);
    delay(20);
  }

  // Run live-camera biometric unlock gate (fast ring anim, turn dial to digit 0-9, press matching Simon button)
  if (!diagMode && !camDiagMode) {
    hal.setSimonButtonLeds(true, true, true);
    camDiag.runIntroUnlock(
      []() -> int { return hal.pollSimonButtonEdge(); },
      []() -> int { return hal.pollEncoderDelta(); },
      [](const float r[24]) { hal.setRing24(r); },
      []() -> bool { handleSerialDebug(); return diagMode || camDiagMode; });
    hal.setSimonButtonLeds(false, false, false);
  }

  // Discard any phantom keypad bytes queued in the C6 FIFO during boot/upload
  hal.flushKeypadQueue();
  // Seed from ESP32 hardware TRNG mixed with boot/unlock timing jitter
  engine.reset(makeFreshSeed(), selectedDiff);
  lastTickMs = millis();

  Serial.printf("[BOOT] VH96 Ready | Mode=%s | Model=%s | Diff=%s | Seed=0x%08X\n",
    diagMode ? "DIAG" : "GAME",
    engine.config.modelLot,
    engine.config.difficulty.name,
    static_cast<unsigned>(engine.config.seed));
  printHelp();
}

void loop() {
  handleSerialDebug();
  hal.pollEncoderFast(); // 1 kHz quadrature poll so fast dial turns never skip clicks!

  const uint32_t now = millis();
  uint32_t pending = now - lastTickMs;
  if (pending >= bomb::TICK_MS) {
    // Clamp runaway catch-up after any long blocking op (e.g. cold flash/I2C stall)
    if (pending > 250u) {
      lastTickMs = now - bomb::TICK_MS;
      pending = bomb::TICK_MS;
    }

    if (camDiagMode) {
      lastTickMs += pending;
      if (camDiag.tick(pending)) {
        camDiagMode = false;
        hal.flushKeypadQueue();
        engine.reset(makeFreshSeed(), static_cast<bomb::DifficultyId>(engine.config.difficulty.id));
        hal.forceDisplayRedraw();
        lastTickMs = millis();
        Serial.println("[CAMDIAG] Exited via screen button -> normal bomb game resumed.");
      }
    } else if (diagMode) {
      lastTickMs += pending;
      if (hal.diagTick(pending)) {
        diagMode = false;
        hal.flushKeypadQueue();
        engine.reset(makeFreshSeed(), static_cast<bomb::DifficultyId>(engine.config.difficulty.id));
        lastTickMs = millis();
        Serial.println("[DIAG] Exited DIAG via touchscreen EXIT button -> normal bomb game resumed.");
      }
    } else {
      // Fixed 20 ms deterministic simulation accumulator locked to real wall-clock millis()
      const uint32_t steps = pending / bomb::TICK_MS;
      const uint32_t stepMs = steps * bomb::TICK_MS;
      lastTickMs += stepMs;

      hal.sampleInputs(inp, stepMs);

      // Secret 3-digit keypad admin codes (000=DIAG, 911=restart, 111/222/333=diff+restart).
      // During EXPLODED, allow ONLY 911 (still blocks 111/222/333/000 from LED/haptic coupling).
      // During STRIKE flash + 1.5s cooldown, disable all admin codes.
      static uint32_t s_lastStrikeMs = 0;
      if (out.coreDisplay.faultFlashMs > 0) {
        s_lastStrikeMs = now;
      }
      const bool inStrikeBlank = (engine.phase != bomb::GamePhase::EXPLODED) &&
                                 (s_lastStrikeMs != 0 && (now - s_lastStrikeMs) < 1500u);
      const bool only911 = (engine.phase == bomb::GamePhase::EXPLODED);
      if (inStrikeBlank) {
        adminKeyBuf[0] = adminKeyBuf[1] = adminKeyBuf[2] = 0;
      } else if (checkKeypadAdminCode(inp.keypadKeyPressed, now, only911)) {
        inp.clearEdges();
        return;
      }

      // Touch input for Hieroglyph Simon (2x2 touch grid; 5-tap DIAG removed)
      const auto td = M5.Touch.getDetail();
      const bool touched = td.isPressed();
      if (touched && !prevGameTouch) {
        if (engine.phase == bomb::GamePhase::RUNNING && engine.stage == bomb::StageId::HIERO_SIMON) {
          inp.coreTouchTapped = true;
          inp.coreTouchX = td.x;
          inp.coreTouchY = td.y;
        }
      }
      prevGameTouch = touched;

      if (!diagMode) {
        static uint8_t s_prevStage = 255;
        static uint8_t s_prevStrikes = 255;
        for (uint32_t s = 0; s < steps; ++s) {
          engine.tick(inp, out, bomb::TICK_MS);
          inp.clearEdges();
          if (static_cast<uint8_t>(engine.stage) != s_prevStage || engine.strikes != s_prevStrikes) {
            Serial.printf("[TRACE] Stage %u -> %u | Strikes %u -> %u | Fault='%s'\n",
              s_prevStage, static_cast<uint8_t>(engine.stage),
              s_prevStrikes, engine.strikes,
              out.coreDisplay.faultText);
            s_prevStage = static_cast<uint8_t>(engine.stage);
            s_prevStrikes = engine.strikes;
          }
          hal.applyImmediateCues(out);
        }
        hal.applyOutputs(out, stepMs);
      }
    }
  }
}
