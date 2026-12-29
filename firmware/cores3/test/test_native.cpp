// ============================================================================
// firmware/cores3/test/test_native.cpp
// Host-side C++17 unit test suite & JS simulator bit-exact parity verifier.
//
// Build & run on macOS/Linux:
//   clang++ -std=c++17 -Wall -Wextra \
//     firmware/cores3/src/core/*.cpp \
//     firmware/cores3/test/test_native.cpp \
//     -o /tmp/test_cores3 && /tmp/test_cores3
// ============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cassert>

#include "../src/core/puzzles.h"

using namespace bomb;

static int g_pass = 0;
static int g_fail = 0;

static void check(bool cond, const char* msg) {
  if (cond) {
    g_pass++;
  } else {
    g_fail++;
    std::fprintf(stderr, "[FAIL] %s\n", msg);
  }
}

static void stepEngine(GameEngine& eng, BombInputs& inp, BombOutputs& out, uint32_t dtMs) {
  eng.tick(inp, out, dtMs);
  inp.clearEdges();
}

static void testInvariants300Seeds() {
  std::printf("=== Suite 1: 300-Seed Invariants (TUTORIAL / NORMAL / HARD) ===\n");
  const DifficultyId diffs[3] = { DifficultyId::TUTORIAL, DifficultyId::NORMAL, DifficultyId::HARD };

  for (int d = 0; d < 3; ++d) {
    DifficultyId diff = diffs[d];
    bool sawExtendedGlyph = false;
    for (uint32_t i = 0; i < 100; ++i) {
      uint32_t seed = 0x12345678u + i * 0x01010101u + static_cast<uint32_t>(d) * 7919u;
      BombConfig cfg = generateBombConfig(seed, diff);

      // 0. Simon glyph pool size (0..5 for TUTORIAL, 16..35 for NORMAL, 16..55 for HARD)
      if (diff == DifficultyId::HARD) {
        check(cfg.simonGlyphId >= 16 && cfg.simonGlyphId < 56, "HARD simon glyph in 16..55");
        if (cfg.simonGlyphId >= 36) sawExtendedGlyph = true;
      } else if (diff == DifficultyId::NORMAL) {
        check(cfg.simonGlyphId >= 16 && cfg.simonGlyphId < 36, "NORMAL simon glyph in 16..35");
      } else {
        check(cfg.simonGlyphId < 6, "TUTORIAL simon glyph in 0..5");
      }

      // 0b. Shortwave Numbers Station targetChan in 4..20 & valid 4-digit PIN
      check(cfg.voicePin.targetChan >= 4 && cfg.voicePin.targetChan <= 20, "voice targetChan away from 0");
      for (int p = 0; p < 4; ++p) {
        check(cfg.voicePin.expectedPin[p] >= '0' && cfg.voicePin.expectedPin[p] <= '9', "voice pin digit valid");
      }

      // 1. Patchbay pins in bounds + zero collision if Probe #1 must stay plugged
      check(cfg.patch.probeBridge.fromPin >= 0 && cfg.patch.probeBridge.fromPin < 12, "patch probe fromPin valid");
      check(cfg.patch.probeBridge.toPin   >= 0 && cfg.patch.probeBridge.toPin   < 12, "patch probe toPin valid");
      check(cfg.patch.shuntBridge.fromPin >= 0 && cfg.patch.shuntBridge.fromPin < 12, "patch shunt fromPin valid");
      check(cfg.patch.shuntBridge.toPin   >= 0 && cfg.patch.shuntBridge.toPin   < 12, "patch shunt toPin valid");
      check(cfg.patch.shuntBridge.fromPin != cfg.patch.shuntBridge.toPin, "patch shunt distinct endpoints");
      if (cfg.patch.mustLeaveProbe) {
        bool collides = bridgeUsesAnyPin(cfg.patch.shuntBridge,
                                         cfg.patch.probeBridge.fromPin,
                                         cfg.patch.probeBridge.toPin);
        check(!collides, "patch shunt must not collide with retained probe pins");
      }

      // 2. Morse 3x3 grid shift never wraps
      check(cfg.morse.beaconIdx < 9 && cfg.morse.targetIdx < 9, "morse indices 0..8");
      int bRow = cfg.morse.beaconIdx / 3;
      int bCol = cfg.morse.beaconIdx % 3;
      int tRow = cfg.morse.targetIdx / 3;
      int tCol = cfg.morse.targetIdx % 3;
      if (diff == DifficultyId::HARD) {
        check(cfg.morse.shiftDist == 1, "HARD morse shiftDist == 1");
        check(bRow + cfg.morse.beaconColor.dRow == tRow, "HARD morse target row matches non-wrapping shift");
        check(bCol + cfg.morse.beaconColor.dCol == tCol, "HARD morse target col matches non-wrapping shift");
      } else {
        check(cfg.morse.shiftDist == 0, "TUTORIAL/NORMAL morse shiftDist == 0");
        check(cfg.morse.beaconIdx == cfg.morse.targetIdx, "TUTORIAL/NORMAL morse target == beacon");
      }

      // 3. Stroop rounds: 4 distinct box colors & 4 distinct keys
      for (uint8_t r = 0; r < cfg.stroopRoundCount; ++r) {
        bool colorSeen[4] = { false, false, false, false };
        for (int s = 0; s < 4; ++s) {
          uint8_t cid = cfg.stroopRounds[r].boxes[s].colorId;
          check(cid < 4 && !colorSeen[cid], "stroop box color distinct");
          if (cid < 4) colorSeen[cid] = true;
          for (int s2 = s + 1; s2 < 4; ++s2) {
            check(cfg.stroopRounds[r].boxes[s].key != cfg.stroopRounds[r].boxes[s2].key,
                  "stroop box keys distinct");
          }
        }
      }
    }
    if (diff == DifficultyId::HARD) {
      check(sawExtendedGlyph, "HARD uses extended glyphs 6..15 across 100 seeds");
    }
  }
}

static void runFullDefusal(uint32_t seed, DifficultyId diff, const char* label) {
  std::printf("=== Suite 2 (%s): Full %s Defusal (seed=0x%08X) ===\n", label, "All-Stage", seed);
  GameEngine eng;
  BombInputs inp;
  BombOutputs out;

  eng.reset(seed, diff);
  check(eng.phase == GamePhase::ARMED_CLOSED, "starts ARMED_CLOSED");

  // Open lid and let 280ms arming transition finish
  inp.lidClosed = false;
  stepEngine(eng, inp, out, 20);
  check(eng.phase == GamePhase::RUNNING, "lid open starts RUNNING");
  check(eng.stage == eng.stageOrder[0], "starts at shuffled stageOrder[0]");

  for (uint8_t step = 0; step < eng.stageCount && eng.phase == GamePhase::RUNNING; ++step) {
    // Let any stage transition settle
    for (int t = 0; t < 40; ++t) stepEngine(eng, inp, out, 20);
    const StageId cur = eng.stage;
    check(cur == eng.stageOrder[step], "stage matches shuffled stageOrder[step]");

    if (cur == StageId::PATCH) {
      const PatchConfig& p = eng.config.patch;
      inp.patchBridges[0] = p.probeBridge;
      inp.patchBridgeCount = 1;
      inp.hasPatchAdded = true;
      inp.patchAdded = p.probeBridge;
      stepEngine(eng, inp, out, 20);
      check(eng.patch.probed, "probe #1 detected");

      if (!p.mustLeaveProbe) {
        inp.patchBridgeCount = 0;
        inp.hasPatchRemoved = true;
        inp.patchRemoved = p.probeBridge;
        stepEngine(eng, inp, out, 20);
      }
      inp.patchBridges[inp.patchBridgeCount++] = p.shuntBridge;
      inp.hasPatchAdded = true;
      inp.patchAdded = p.shuntBridge;
      stepEngine(eng, inp, out, 20);
      check(eng.patch.solved, "PATCH solved");
    } else if (cur == StageId::SIMON) {
      while (!eng.simon.solved && eng.strikes < 3) {
        const uint8_t round = eng.simon.stage;
        for (uint8_t i = 0; i < round && !eng.simon.solved; ++i) {
          uint8_t flashCol = eng.config.simonSequence[i];
          uint8_t pressCol = translateSimonColor(flashCol, eng.config.simonGlyphId,
                                                 eng.strikes, eng.config.difficulty.simonInvertPhase);
          inp.simonBtnPressed[pressCol] = true;
          stepEngine(eng, inp, out, 20);
        }
        stepEngine(eng, inp, out, 20);
      }
      check(eng.simon.solved, "SIMON solved");
    } else if (cur == StageId::SAFE) {
      for (uint8_t s = 0; s < eng.config.safeStepCount; ++s) {
        const SafeWordDef& sw = eng.config.safeSteps[s];
        uint8_t target = currentSafeTargetPos(eng.safe);
        int8_t dir = sw.dir;
        if (s == 0) {
          int guard = 0;
          while (eng.safe.pos != target && guard++ < 40) {
            inp.encoderDelta = dir;
            stepEngine(eng, inp, out, 20);
          }
          for (int k = 0; k < 2; ++k) { inp.encoderDelta = dir; stepEngine(eng, inp, out, 20); }
          for (int k = 0; k < 3; ++k) { inp.encoderDelta = -dir; stepEngine(eng, inp, out, 20); }
          inp.encoderDelta = dir;
          stepEngine(eng, inp, out, 20);
          check(eng.safe.pos == target, "safe overshoot recovery landed on target");
        } else {
          int steps = 0;
          do { inp.encoderDelta = dir; stepEngine(eng, inp, out, 20); steps++; }
          while (eng.safe.pos != target && steps < 30);
        }
        uint32_t waited = 0;
        while (waited < eng.config.difficulty.dialHoldMs + 100 && eng.stage == StageId::SAFE && eng.safe.step == s) {
          stepEngine(eng, inp, out, 20);
          waited += 20;
        }
      }
      check(eng.safe.solved, "SAFE solved");
    } else if (cur == StageId::LABYRINTH) {
      const uint8_t targetHole = currentLabTargetHole(eng.config, eng.strikes);
      const LabHoleDef& h = LAB_HOLES[(targetHole - 1) % 9];
      eng.lab.x = h.x;
      eng.lab.y = h.y;
      eng.lab.vx = 0.0f;
      eng.lab.vy = 0.0f;
      for (int t = 0; t < 40 && !eng.lab.solved; ++t) stepEngine(eng, inp, out, 20);
      check(eng.lab.solved, "LABYRINTH solved");
    } else if (cur == StageId::MORSE) {
      const char* rawDots = eng.config.morse.targetRawDots;
      size_t len = std::strlen(rawDots);
      for (size_t i = 0; i < len; ++i) {
        if (rawDots[i] == '.') {
          if (i == 0) {
            inp.morseQuickTap = true;
            stepEngine(eng, inp, out, 20);
          } else {
            inp.morseBtnDown = true;
            stepEngine(eng, inp, out, 60);
            inp.morseBtnDown = false;
            stepEngine(eng, inp, out, 20);
          }
        } else {
          inp.morseBtnDown = true;
          stepEngine(eng, inp, out, eng.config.difficulty.morseTxDashMs + 100);
          inp.morseBtnDown = false;
          stepEngine(eng, inp, out, 20);
        }
        stepEngine(eng, inp, out, 100);
      }
      for (uint32_t w = 0; w < eng.config.difficulty.morseSubmitPauseMs + 200; w += 20) {
        stepEngine(eng, inp, out, 20);
        if (eng.morse.solved) break;
      }
      check(eng.morse.solved, "MORSE solved");
    } else if (cur == StageId::SLIDERS) {
      for (int t = 0; t < 3; ++t) {
        int guard = 0;
        while (!eng.sliders.locked[t] && guard++ < 600) {
          constexpr float MARKER_HALF = 5.0f;
          constexpr float TRAVEL_PX = static_cast<float>(SLIDER_BOT_Y - SLIDER_TOP_Y) - MARKER_HALF * 2.0f;
          const float y = static_cast<float>(SLIDER_TOP_Y) + MARKER_HALF + eng.sliders.posNorm[t] * TRAVEL_PX;
          const float zoneH = static_cast<float>(SLIDER_BOT_Y - SLIDER_TOP_Y) / static_cast<float>(SLIDER_ZONES);
          int zone = static_cast<int>(std::ceil((y - static_cast<float>(SLIDER_TOP_Y)) / zoneH));
          if (zone < 1) zone = 1;
          if (zone > SLIDER_ZONES) zone = SLIDER_ZONES;
          if (static_cast<uint8_t>(zone) == eng.sliders.targets[t]) {
            inp.simonBtnPressed[eng.sliders.btnOrder[t] % 3] = true;
          }
          stepEngine(eng, inp, out, 20);
        }
      }
      check(eng.sliders.solved, "SLIDERS solved");
    } else if (cur == StageId::KEYPAD) {
      bool parOn = (eng.config.featureMask & FEATURE_PAR) != 0;
      for (uint8_t r = 0; r < eng.config.stroopRoundCount; ++r) {
        StroopExpected exp = computeStroopExpected(eng.config.stroopRounds[r], parOn,
                                                   eng.config.difficulty.stroopParMirrorsSlots());
        inp.keypadKeyPressed = exp.key;
        stepEngine(eng, inp, out, 20);
      }
      check(eng.keypad.solved, "KEYPAD (STROOP) solved");
    } else if (cur == StageId::HIERO_SIMON) {
      const HieroSetDef& hset = HIERO_SETS[eng.hiero.setId % 3];
      const bool useB = eng.hiero.useSerMap && eng.hiero.serOn;
      while (!eng.hiero.solved && eng.strikes == 0) {
        const uint8_t seqPos = eng.hiero.reverseOrder
          ? static_cast<uint8_t>(eng.hiero.stage - 1 - eng.hiero.inputIdx)
          : eng.hiero.inputIdx;
        const uint8_t flashedInSet = eng.hiero.sequence[seqPos] & 0x03;
        const uint8_t expectedInSet = useB ? hset.mapB[flashedInSet] : hset.mapA[flashedInSet];
        int tile = 0;
        for (int i = 0; i < 4; ++i) {
          if ((eng.hiero.tileOrder[i] & 0x03) == expectedInSet) { tile = i; break; }
        }
        inp.coreTouchTapped = true;
        inp.coreTouchX = ((tile % 2) == 0) ? 80 : 240;
        inp.coreTouchY = ((tile / 2) == 0) ? 90 : 185;
        stepEngine(eng, inp, out, 20);
      }
      check(eng.hiero.solved, "HIERO_SIMON solved");
    } else if (cur == StageId::VOICE_PIN) {
      bool spokeOffFreq = false;
      for (int t = 0; t < 40; ++t) {
        eng.tick(inp, out, 20);
        if (out.voiceSpeakChar >= 'A' && out.voiceSpeakChar <= 'Z') spokeOffFreq = true;
        inp.clearEdges();
      }
      check(!spokeOffFreq, "VOICE_PIN silent off-frequency");
      int guard = 0;
      bool gotSquelch = false;
      while (eng.voicePin.tunedChan != eng.config.voicePin.targetChan && guard++ < 30) {
        inp.encoderDelta = 1;
        eng.tick(inp, out, 20);
        if (out.voiceSpeakChar == '!') gotSquelch = true;
        inp.clearEdges();
      }
      check(eng.voicePin.tunedChan == eng.config.voicePin.targetChan, "tuned rotary encoder to targetChan");
      check(gotSquelch, "carrier lock triggered squelch cue");
      bool gotChime = false, spokeWord = false;
      for (int t = 0; t < 90; ++t) {
        eng.tick(inp, out, 20);
        if (out.voiceSpeakChar == '~') gotChime = true;
        if (out.voiceSpeakChar >= 'A' && out.voiceSpeakChar <= 'Z') spokeWord = true;
        inp.clearEdges();
      }
      check(gotChime, "locked station played interval chime");
      check(spokeWord, "locked station spoke NATO word");
      inp.keypadKeyPressed = '9';
      stepEngine(eng, inp, out, 20);
      inp.keypadKeyPressed = '*';
      stepEngine(eng, inp, out, 20);
      check(eng.voicePin.enteredLen == 0, "VOICE_PIN '*' clears typed digits");
      inp.keypadKeyPressed = '#';
      stepEngine(eng, inp, out, 20);
      for (int i = 0; i < 4; ++i) {
        inp.keypadKeyPressed = eng.config.voicePin.expectedPin[i];
        stepEngine(eng, inp, out, 20);
      }
      check(eng.voicePin.solved, "VOICE_PIN solved");
    }
  }
  check(eng.phase == GamePhase::DEFUSED, "Final stage solved -> DEFUSED");
  check(eng.strikes == 0, "clean defusal had 0 strikes");
}

static void testHardStrikeCapAndImu() {
  std::printf("=== Suite 3: HARD 3-Strike Cap & Nitroglycerine IMU Guard ===\n");
  GameEngine eng;
  BombInputs inp;
  BombOutputs out;
  eng.reset(0xDEADBEEFu, DifficultyId::HARD);
  inp.lidClosed = false;
  stepEngine(eng, inp, out, 20);

  // Verify slow 180-deg flip (10 deg/s < 12 deg/s HARD limit) causes 0 agitation
  inp.tiltDeg = 180.0f;
  inp.angularRateDegS = 10.0f;
  for (int i = 0; i < 50; ++i) stepEngine(eng, inp, out, 20);
  check(eng.strikes == 0, "slow 180-deg flip causes 0 strikes");

  // Trigger 3 IMU strikes by violent shaking
  inp.angularRateDegS = 200.0f;
  for (int i = 0; i < 600 && eng.phase == GamePhase::RUNNING; ++i) {
    stepEngine(eng, inp, out, 20);
  }
  check(eng.strikes == 3, "HARD detonates at 3 strikes");
  check(eng.phase == GamePhase::EXPLODED, "phase becomes EXPLODED on strike cap");
}

static void dumpParitySummary(uint32_t seed, DifficultyId diff, const char* label) {
  BombConfig c = generateBombConfig(seed, diff);
  bool parOn = (c.featureMask & FEATURE_PAR) != 0;
  StroopExpected s0 = computeStroopExpected(c.stroopRounds[0], parOn, c.difficulty.stroopParMirrorsSlots());
  std::printf("PARITY|%s|0x%08X|%s|mask=%u|probe=%d-%d|read=%s|leave=%d|shunt=%d-%d|glyph=%u|safe0=%s|morse=%s->%s(%s)|stroop0=%s/%u->%c|voice=ch%u:%c%c%c=>%s\n",
    label,
    seed,
    c.modelLot,
    c.featureMask,
    c.patch.probeBridge.fromPin, c.patch.probeBridge.toPin,
    c.patch.readingCode,
    c.patch.mustLeaveProbe ? 1 : 0,
    c.patch.shuntBridge.fromPin, c.patch.shuntBridge.toPin,
    c.simonGlyphId,
    c.safeSteps[0].word,
    c.morse.beaconWord,
    c.morse.targetWord,
    c.morse.targetRawDots,
    c.stroopRounds[0].wordText,
    c.stroopRounds[0].inkColorId,
    s0.key,
    c.voicePin.targetChan,
    c.voicePin.words[0], c.voicePin.words[1], c.voicePin.words[2],
    c.voicePin.expectedPin
  );
}

static void testBootFaultWhenWiresPresent() {
  std::printf("=== Suite 3b: Boot Fault When Patchbay Wires Present ===\n");
  GameEngine eng;
  BombInputs inp;
  BombOutputs out;
  eng.reset(0x12345678u, DifficultyId::NORMAL);

  // Pre-place leftover jumper before opening lid
  inp.patchBridges[0] = { 0, 6 };
  inp.patchBridgeCount = 1;
  inp.lidClosed = false;
  for (int i = 0; i < 10; ++i) stepEngine(eng, inp, out, 20);
  check(eng.phase == GamePhase::BOOT_FAULT, "lid open with patch wires -> BOOT_FAULT");
  check(eng.strikes == 0, "BOOT_FAULT adds 0 strikes");
  check(eng.remainingMs == eng.config.difficulty.initialTimeMs, "BOOT_FAULT pauses countdown");
  check(std::strcmp(out.clockText, "----") == 0, "BOOT_FAULT blanks clock to ----");

  // Remove leftover jumper -> automatically arms into RUNNING
  inp.patchBridgeCount = 0;
  inp.hasPatchRemoved = true;
  inp.patchRemoved = { 0, 6 };
  stepEngine(eng, inp, out, 20);
  check(eng.phase == GamePhase::RUNNING, "clearing patchbay wires -> RUNNING");
  check(eng.strikes == 0, "clearing leftover wire triggers 0 strikes");
}

static void testDifficultyEnumsAndStroopVariants() {
  std::printf("=== Suite 3c: Difficulty Enums & STROOP Corner Variants ===\n");
  // Ensure enum numeric values stay stable across rename to TUTORIAL
  check(static_cast<uint8_t>(DifficultyId::TUTORIAL) == 0, "DifficultyId::TUTORIAL == 0");
  check(static_cast<uint8_t>(DifficultyId::NORMAL) == 1, "DifficultyId::NORMAL == 1");
  check(static_cast<uint8_t>(DifficultyId::HARD) == 2, "DifficultyId::HARD == 2");
  check(std::strcmp(makeDifficultyProfile(DifficultyId::TUTORIAL).name, "TUTORIAL") == 0, "TUTORIAL display name is TUTORIAL");
  check(std::strcmp(makeDifficultyProfile(DifficultyId::NORMAL).name, "NORMAL") == 0, "NORMAL display name is NORMAL");
  check(std::strcmp(makeDifficultyProfile(DifficultyId::HARD).name, "HARD") == 0, "HARD display name is HARD");

  // TUTORIAL never emits corner shading
  BombConfig easyCfg = generateBombConfig(0x10101010u, DifficultyId::TUTORIAL);
  bool easyAllZero = true;
  for (uint8_t r = 0; r < easyCfg.stroopRoundCount; ++r) {
    if (easyCfg.stroopRounds[r].cornerMask != 0) easyAllZero = false;
  }
  check(easyAllZero, "TUTORIAL STROOP cornerMask is always 0");

  // UL (1): 4x4 lookup grid (RED word, BLUE ink -> Slot 4 = index 3)
  StroopRoundConfig ul = { 0, "RED", 1, 1, { {'7', 0}, {'4', 1}, {'2', 2}, {'9', 3} } };
  check(computeStroopExpected(ul, false, false).slotIdx == 3, "STROOP UL grid (RED/BLUE) -> Slot 4");
  // UR (2): missing color leftmost (RED word, BLUE ink -> GREEN=2 at slot 2 is leftmost missing)
  StroopRoundConfig ur = { 0, "RED", 1, 2, { {'7', 0}, {'4', 1}, {'2', 2}, {'9', 3} } };
  check(computeStroopExpected(ur, false, false).slotIdx == 2, "STROOP UR missing leftmost -> Slot 3");
  // Both (3): ink box key check (odd -> press it, even -> Slot 2, symbol -> Slot 3)
  StroopRoundConfig bOdd = { 0, "RED", 1, 3, { {'7', 0}, {'4', 2}, {'2', 3}, {'5', 1} } };
  check(computeStroopExpected(bOdd, false, false).slotIdx == 3, "STROOP Both odd ink key -> ink box");
  StroopRoundConfig bEven = { 0, "RED", 1, 3, { {'7', 0}, {'4', 1}, {'2', 2}, {'9', 3} } };
  check(computeStroopExpected(bEven, false, false).slotIdx == 1, "STROOP Both even ink key -> Slot 2");
  StroopRoundConfig bSym = { 0, "RED", 1, 3, { {'7', 0}, {'*', 1}, {'2', 2}, {'9', 3} } };
  check(computeStroopExpected(bSym, false, false).slotIdx == 2, "STROOP Both symbol ink key -> Slot 3");
}

static void testUpdatesPoolsCountsAndAntiRepeat() {
  std::printf("=== Suite 3d: NORMAL 5-Puzzle Cap, Expanded Pools & Anti-Repeat ===\n");
  GameEngine eng;
  eng.reset(0x22222222u, DifficultyId::NORMAL);
  check(eng.stageCount == 5, "NORMAL caps puzzles per game to 5");

  // Consecutive resets avoid repeating first stage, shortwave phrase, hiero set, or simon glyph
  for (int i = 0; i < 20; ++i) {
    const uint8_t prevFirst = static_cast<uint8_t>(eng.stageOrder[0]);
    const uint8_t prevVoice = eng.config.voicePin.phraseIdx;
    const uint8_t prevHiero = eng.config.hieroSetId;
    const uint8_t prevGlyph = eng.config.simonGlyphId;
    eng.reset(0x33333333u + static_cast<uint32_t>(i), DifficultyId::NORMAL);
    check(eng.stageCount == 5, "NORMAL stays 5 puzzles across resets");
    check(static_cast<uint8_t>(eng.stageOrder[0]) != prevFirst, "anti-repeat changes starting stage");
    check(eng.config.voicePin.phraseIdx != prevVoice, "anti-repeat changes shortwave phrase");
    check(eng.config.hieroSetId != prevHiero, "anti-repeat changes hieroglyph set");
    check(eng.config.simonGlyphId != prevGlyph, "anti-repeat changes simon glyph");
  }

  // Verify expanded pools are actually reachable (Morse 24 words, NATO 32 phrases)
  bool sawNewMorse = false;
  bool sawNewVoice = false;
  for (uint32_t s = 1; s <= 120; ++s) {
    BombConfig c = generateBombConfig(s * 0x9e3779b9u, DifficultyId::NORMAL);
    if (c.voicePin.phraseIdx >= 16) sawNewVoice = true;
    for (int g = 0; g < 9; ++g) {
      if (c.morse.grid[g].easyLetter == ' ') sawNewMorse = true;
    }
  }
  check(sawNewMorse, "NORMAL draws from expanded 24-word Morse pool");
  check(sawNewVoice, "NORMAL draws from expanded 32-phrase Shortwave pool");

  // Verify TUTORIAL Morse stays on the original 9 unique single-letter words
  bool tutorialClean = true;
  for (uint32_t s = 1; s <= 50; ++s) {
    BombConfig c = generateBombConfig(s * 0x85ebca6bu, DifficultyId::TUTORIAL);
    for (int g = 0; g < 9; ++g) {
      if (c.morse.grid[g].easyLetter == ' ') tutorialClean = false;
    }
  }
  check(tutorialClean, "TUTORIAL Morse keeps original 9 unique single-letter words");
}

int main() {
  testInvariants300Seeds();
  runFullDefusal(0x10101010u, DifficultyId::TUTORIAL, "TUTORIAL");
  runFullDefusal(0xCAFEBABEu, DifficultyId::NORMAL,   "NORMAL");
  runFullDefusal(0xDEADBEEFu, DifficultyId::HARD,     "HARD");
  testHardStrikeCapAndImu();
  testBootFaultWhenWiresPresent();
  testDifficultyEnumsAndStroopVariants();
  testUpdatesPoolsCountsAndAntiRepeat();

  std::printf("\n=== Suite 4: Bit-Exact JS/C++ Parity Vectors ===\n");
  dumpParitySummary(0x10101010u, DifficultyId::TUTORIAL, "TUTORIAL");
  dumpParitySummary(0xCAFEBABEu, DifficultyId::NORMAL, "NORMAL");
  dumpParitySummary(0xDEADBEEFu, DifficultyId::HARD,   "HARD");

  std::printf("\nRAM footprint: GameEngine=%zu B, BombInputs=%zu B, BombOutputs=%zu B (Total=%zu B)\n",
    sizeof(GameEngine), sizeof(BombInputs), sizeof(BombOutputs),
    sizeof(GameEngine) + sizeof(BombInputs) + sizeof(BombOutputs));
  std::printf("TOTAL: %d passed, %d failed\n", g_pass, g_fail);
  return (g_fail == 0) ? 0 : 1;
}
