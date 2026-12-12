// ============================================================================
// firmware/cores3/src/core/config.h
// Pure C++17 constants, modular DIFFICULTY_PROFILES, and TM-31 rule tables.
// Bit-for-bit mirror of sim/core/config.js — zero Arduino/ESP dependencies!
// ============================================================================
#pragma once

#include <cstdint>

namespace bomb {

constexpr uint32_t TICK_MS = 20; // 50 Hz fixed simulation loop

enum class DifficultyId : uint8_t {
  EASY   = 0,
  NORMAL = 1,
  HARD   = 2,
};

struct DifficultyConfig {
  uint8_t  id;
  const char* name;
  uint32_t initialTimeMs;
  uint8_t  maxStrikes;
  float    strikeTimeMult;
  float    imuSafeRateDegS;
  float    imuHeatGainScale;
  float    imuHeatDecayPerS;

  // Stage 1: Patchbay (Live Multimeter Probing)
  bool     patchAllowErrata1;
  bool     patchAllowErrata2;
  bool     patchAlwaysLeaveProbe;

  // Stage 2: Simon (3-Phase Channel Handshake)
  uint8_t  simonMaxStage;
  bool     simonStrikeInversion;
  uint32_t simonFlashOnMs;
  uint32_t simonFlashGapMs;

  // Stage 3: Safe Cracker
  uint8_t  safeTumblers;
  bool     safeAllowDeltas;
  bool     safeUseHomophones;
  bool     safeNetReversesDir;
  uint32_t safeHoldMs;

  // Stage 4: Morse (3x3 Grid + RGB Beacon)
  uint32_t morseUnitMs;
  uint32_t morseTxDashMs;
  uint32_t morseSubmitPauseMs;
  bool     morseUseColorOffset;
  bool     morseAllowDoubleShift;
  bool     morseShowRawDotsOnScreen;

  // Stage 5: Keypad (Stroop Override Test)
  uint8_t  stroopRounds;
  bool     stroopIncludeSymbols;
  bool     stroopParMirrorsSlots;
  bool     stroopResetOnStrike;
};

// Modular Difficulty Profiles — adjust any parameter here to tune gameplay!
constexpr DifficultyConfig DIFFICULTY_PROFILES[3] = {
  // 0: EASY
  {
    0, "EASY",
    7u * 60u * 1000u, 5, 0.08f,
    70.0f, 1.2f, 36.0f,
    false, false, true,
    3, false, 500, 260,
    2, false, false, false, 700,
    320, 280, 2000, false, false, true,
    3, false, false, false
  },
  // 1: NORMAL
  {
    1, "NORMAL",
    5u * 60u * 1000u, 5, 0.14f,
    45.0f, 1.8f, 28.0f,
    true, true, false,
    4, true, 420, 220,
    3, true, true, false, 850,
    240, 240, 1800, false, false, false,
    4, true, false, false
  },
  // 2: HARD
  {
    2, "HARD",
    4u * 60u * 1000u, 3, 0.25f,
    35.0f, 2.3f, 22.0f,
    true, true, false,
    5, true, 320, 180,
    3, true, true, true, 850,
    185, 220, 1500, true, false, false,
    5, true, true, true
  }
};

constexpr uint32_t STAGE_TRANSITION_MS    = 440;
constexpr float    IMU_STRIKE_HEAT        = 100.0f;
constexpr uint32_t IMU_STRIKE_COOLDOWN_MS = 2500;
constexpr float    OLED_PEEK_MIN_TILT_DEG = 50.0f;
constexpr uint32_t SIMON_REPEAT_PAUSE_MS  = 1500;
constexpr uint8_t  SAFE_STEPS             = 24;
constexpr uint32_t MORSE_DEBOUNCE_MS      = 15;

enum class GamePhase : uint8_t {
  ARMED_CLOSED = 0,
  RUNNING      = 1,
  DEFUSED      = 2,
  EXPLODED     = 3,
};

enum class StageId : uint8_t {
  PATCH  = 0,
  SIMON  = 1,
  SAFE   = 2,
  MORSE  = 3,
  KEYPAD = 4,
};

enum class HapticEffect : uint8_t {
  NONE        = 0,
  DETENT_TICK = 1, // DRV2605L effect #1
  BUTTON_TAP  = 2, // DRV2605L effect #10
  RELAY_CLACK = 3, // DRV2605L effect #14
  WARNING     = 4, // DRV2605L effect #47
  STRIKE      = 5, // DRV2605L effect #16
  HEARTBEAT   = 6, // DRV2605L effect #12
};

enum class SoundEffect : uint8_t {
  NONE        = 0,
  ARM_OPEN    = 1,
  TICK        = 2,
  DETENT      = 3,
  SIMON_R     = 4,
  SIMON_Y     = 5,
  SIMON_B     = 6,
  KEY_BEEP    = 7,
  MORSE_DOT   = 8,
  RELAY_SOFT  = 10,
  RELAY_STAGE = 11,
  STRIKE      = 12,
  DEFUSED     = 13,
  EXPLODED    = 14,
};

struct Rgb {
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

struct PatchBridge {
  int8_t fromPin; // 0..5 = 0xA1..0xA6, 6..11 = 0xB1..0xB6
  int8_t toPin;
};

struct PatchReadingDef {
  uint8_t id;
  const char* code;
  bool leaveDefault;
  PatchBridge primary;
  PatchBridge fallback;
};

constexpr PatchReadingDef PATCH_READINGS[4] = {
  { 0, "48V SPIKE",   true,  { 5, 11 }, { 0,  6 } },
  { 1, "FLATLINE",    false, { 0,  4 }, { 1,  5 } },
  { 2, "SQUARE SYNC", true,  { 7, 10 }, { 6, 11 } },
  { 3, "PHASE DRIFT", false, { 4,  6 }, { 3, 11 } },
};

struct SimonGlyphDef {
  uint8_t id;
  const char* code;
  uint8_t normal[3];
  uint8_t inverted[3];
};

constexpr SimonGlyphDef SIMON_GLYPHS[6] = {
  { 0, "RETICLE",   { 2, 0, 1 }, { 1, 2, 0 } },
  { 1, "PRISM",     { 1, 2, 0 }, { 2, 1, 0 } },
  { 2, "TRIDENT",   { 2, 1, 0 }, { 0, 2, 1 } },
  { 3, "HOURGLASS", { 0, 2, 1 }, { 1, 0, 2 } },
  { 4, "COIL",      { 1, 0, 2 }, { 2, 0, 1 } },
  { 5, "ORBIT",     { 0, 1, 2 }, { 2, 0, 1 } },
};

struct SafeWordDef {
  const char* word;
  int8_t dir;       // +1 CW, -1 CCW
  bool isDelta;     // false=ABS, true=DELTA
  uint8_t val;
};

constexpr SafeWordDef SAFE_WORDS_EASY[8] = {
  { "ALPHA",  1, false,  6 }, { "BRAVO", -1, false, 18 },
  { "DELTA",  1, false, 12 }, { "ECHO",  -1, false,  3 },
  { "KILO",   1, false, 21 }, { "LIMA",  -1, false,  9 },
  { "OSCAR",  1, false, 15 }, { "TANGO", -1, false,  0 },
};

constexpr SafeWordDef SAFE_WORDS_HOMOPHONE[16] = {
  { "TWO",    1, false, 12 }, { "TOO",    1, true,  10 }, { "TO",    -1, true,   6 }, { "DO",    -1, false,  6 },
  { "FOUR",   1, false,  4 }, { "FOR",   -1, true,   9 }, { "FORE",   1, true,   7 }, { "FLOOR", -1, false, 18 },
  { "RIGHT",  1, true,   8 }, { "WRITE", -1, false, 15 }, { "RED",    1, false,  9 }, { "READ",  -1, true,   5 },
  { "WAIT",  -1, false, 21 }, { "WEIGHT", 1, true,  11 }, { "EIGHT",  1, false,  8 }, { "ATE",   -1, true,  12 },
};

struct MorseWordDef {
  const char* word;
  const char* reply;
  const char* pattern;    // Display spaced dots/dashes
  const char* rawDots;    // Concatenated match string
};

constexpr MorseWordDef MORSE_GRID_WORDS[9] = {
  { "BOX", "AT", ".- -",     ".--"     },
  { "SKY", "IN", ".. -.",    "..-."    },
  { "ARM", "ME", "-- .",     "--."     },
  { "KEY", "NO", "-. ---",   "-.---"   },
  { "PIN", "UP", "..- .--.", "..-.--." },
  { "RED", "ON", "--- -.",   "----."   },
  { "HOT", "IT", ".. -",     "..-"     },
  { "RUN", "GO", "--. ---",  "--.---"  },
  { "SET", "HI", ".... ..",  "......"  },
};

struct MorseColorDef {
  uint8_t id;
  const char* name;
  Rgb rgb;
  int8_t dRow;
  int8_t dCol;
};

constexpr MorseColorDef MORSE_COLORS[4] = {
  { 0, "AMBER", { 255, 165,  25 }, -1,  0 },
  { 1, "GREEN", {  40, 230,  95 },  1,  0 },
  { 2, "CYAN",  {  40, 210, 255 },  0, -1 },
  { 3, "RED",   { 255,  55,  55 },  0,  1 },
};

struct StroopColorDef {
  uint8_t id;
  const char* name;
  uint16_t rgb565; // M5GFX RGB565 color
};

constexpr StroopColorDef STROOP_COLORS[4] = {
  { 0, "RED",    0xF228 }, // #ef4444
  { 1, "BLUE",   0x3DFF }, // #38bdf8
  { 2, "GREEN",  0x4EF0 }, // #4ade80
  { 3, "YELLOW", 0xFF08 }, // #fde047
};

constexpr uint8_t FEATURE_SER = 1u << 0;
constexpr uint8_t FEATURE_PAR = 1u << 1;
constexpr uint8_t FEATURE_USB = 1u << 2;
constexpr uint8_t FEATURE_NET = 1u << 3;

inline const char* morseCodeForChar(char ch) {
  switch (ch) {
    case 'A': return ".-";   case 'B': return "-..."; case 'C': return "-.-.";
    case 'D': return "-..";  case 'E': return ".";    case 'F': return "..-.";
    case 'G': return "--.";  case 'H': return "...."; case 'I': return "..";
    case 'J': return ".---"; case 'K': return "-.-";  case 'L': return ".-..";
    case 'M': return "--";   case 'N': return "-.";   case 'O': return "---";
    case 'P': return ".--."; case 'Q': return "--.-"; case 'R': return ".-.";
    case 'S': return "...";  case 'T': return "-";    case 'U': return "..-";
    case 'V': return "...-"; case 'W': return ".--";  case 'X': return "-..-";
    case 'Y': return "-.--"; case 'Z': return "--..";
    default:  return "";
  }
}

} // namespace bomb
