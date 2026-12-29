// ============================================================================
// firmware/cores3/src/core/config.h
// Pure C++17 constants, modular DIFFICULTY_PROFILES, and VH96 rule tables.
// Bit-for-bit mirror of sim/core/config.js — zero Arduino/ESP dependencies!
// ============================================================================
#pragma once

#include <cstdint>

namespace bomb {

constexpr uint32_t TICK_MS = 20; // 50 Hz fixed simulation loop

enum class DifficultyId : uint8_t { TUTORIAL = 0, NORMAL = 1, HARD = 2 };

// Semantic difficulty levels (readable presets instead of raw boolean flags)
enum class PatchLevel  : uint8_t { BASIC, FULL_ERRATA };
enum class DialLevel   : uint8_t { NATO_ABS, HOMOPHONES, HOMOPHONES_NET_FLIP };
enum class MorseLevel  : uint8_t { SHOW_DOTS, REPLY_CODE, COLOR_SHIFT };
enum class StroopLevel : uint8_t { DIGITS_ONLY, STANDARD, HARD_PAR_MIRROR };
enum class VoiceLevel  : uint8_t { OFF, STANDARD, USB_REVERSE };

struct DifficultyConfig {
  uint8_t     id                = 1;
  const char* name              = "NORMAL";
  uint32_t    initialTimeMs     = 5u * 60u * 1000u;
  uint8_t     maxStrikes        = 5;
  float       strikeTimeMult    = 0.14f;
  uint8_t     puzzlesPerGame    = 0;    // 0 = all available stages, >0 = random subset per bomb

  // Nitroglycerine Agitation Guard
  float       imuSafeRateDegS   = 18.0f;
  float       imuHeatGainScale  = 6.5f;
  float       imuHeatDecayPerS  = 16.0f;

  // Per-subsystem difficulty settings
  PatchLevel  patchLevel        = PatchLevel::FULL_ERRATA;

  uint8_t     simonRounds       = 4;
  uint8_t     simonGlyphStart   = 0;    // 0 on TUTORIAL/HARD, 16 on NORMAL
  uint8_t     simonGlyphPool    = 6;    // 6 on TUTORIAL, 20 on NORMAL, 16 on HARD
  bool        simonInvertPhase  = true;
  uint32_t    simonFlashOnMs    = 420;
  uint32_t    simonFlashGapMs   = 220;

  uint8_t     dialStops         = 3;
  DialLevel   dialLevel         = DialLevel::HOMOPHONES;
  uint32_t    dialHoldMs        = 850;

  MorseLevel  morseLevel        = MorseLevel::REPLY_CODE;
  uint32_t    morseUnitMs       = 240;
  uint32_t    morseTxDashMs     = 240;
  uint32_t    morseSubmitPauseMs = 1800;

  uint8_t     stroopRounds      = 4;
  StroopLevel stroopLevel       = StroopLevel::STANDARD;

  VoiceLevel  voiceLevel        = VoiceLevel::STANDARD;

  // Labyrinth (IMU tilt ball maze)
  bool        labUseFlags          = true;
  bool        labStrikeParityTwist = false;

  // Sliders (3 ping-pong touch tracks)
  bool        slidersUseFlags      = true;
  float       sliderSpeed          = 52.0f;

  // Derived capability helpers (keeps puzzle logic crisp)
  constexpr bool patchAllowErrata()      const { return patchLevel == PatchLevel::FULL_ERRATA; }
  constexpr bool patchAlwaysLeaveProbe() const { return patchLevel == PatchLevel::BASIC; }
  constexpr bool dialUseHomophones()     const { return dialLevel != DialLevel::NATO_ABS; }
  constexpr bool dialAllowDeltas()       const { return dialLevel != DialLevel::NATO_ABS; }
  constexpr bool dialNetReversesDir()    const { return dialLevel == DialLevel::HOMOPHONES_NET_FLIP; }
  constexpr bool morseUseColorOffset()   const { return morseLevel == MorseLevel::COLOR_SHIFT; }
  constexpr bool morseShowRawDots()      const { return morseLevel == MorseLevel::SHOW_DOTS; }
  constexpr bool stroopIncludeSymbols()  const { return stroopLevel != StroopLevel::DIGITS_ONLY; }
  constexpr bool stroopParMirrorsSlots() const { return stroopLevel == StroopLevel::HARD_PAR_MIRROR; }
  constexpr bool stroopResetOnStrike()   const { return stroopLevel == StroopLevel::HARD_PAR_MIRROR; }
  constexpr bool voicePinEnabled()       const { return voiceLevel != VoiceLevel::OFF; }
  constexpr bool voiceUsbReversesPin()   const { return voiceLevel == VoiceLevel::USB_REVERSE; }
};

// Named-key Difficulty Profiles (C++17 constexpr — zero magic positional blocks!)
constexpr DifficultyConfig makeDifficultyProfile(DifficultyId id) {
  DifficultyConfig c{};
  switch (id) {
    case DifficultyId::TUTORIAL:
      c.id                 = 0;
      c.name               = "TUTORIAL";
      c.initialTimeMs      = 7u * 60u * 1000u;
      c.maxStrikes         = 5;
      c.strikeTimeMult     = 0.08f;
      c.imuSafeRateDegS    = 25.0f;
      c.imuHeatGainScale   = 4.0f;
      c.imuHeatDecayPerS   = 20.0f;
      c.patchLevel         = PatchLevel::BASIC;
      c.simonRounds        = 3;
      c.simonGlyphPool     = 6;
      c.simonInvertPhase   = false;
      c.simonFlashOnMs     = 500;
      c.simonFlashGapMs    = 260;
      c.dialStops          = 2;
      c.dialLevel          = DialLevel::NATO_ABS;
      c.dialHoldMs         = 700;
      c.morseLevel         = MorseLevel::SHOW_DOTS;
      c.morseUnitMs        = 320;
      c.morseTxDashMs      = 280;
      c.morseSubmitPauseMs = 2000;
      c.stroopRounds       = 3;
      c.stroopLevel        = StroopLevel::DIGITS_ONLY;
      c.voiceLevel         = VoiceLevel::OFF;
      c.labUseFlags        = false;
      c.labStrikeParityTwist = false;
      c.slidersUseFlags    = false;
      c.sliderSpeed        = 34.0f;
      break;

    case DifficultyId::NORMAL:
      c.id                 = 1;
      c.name               = "NORMAL";
      c.initialTimeMs      = 5u * 60u * 1000u;
      c.maxStrikes         = 5;
      c.strikeTimeMult     = 0.14f;
      c.puzzlesPerGame     = 5;
      c.imuSafeRateDegS    = 32.0f;
      c.imuHeatGainScale   = 4.0f;
      c.imuHeatDecayPerS   = 22.0f;
      c.patchLevel         = PatchLevel::FULL_ERRATA;
      c.simonRounds        = 4;
      c.simonGlyphStart    = 16;
      c.simonGlyphPool     = 20;
      c.simonInvertPhase   = true;
      c.simonFlashOnMs     = 420;
      c.simonFlashGapMs    = 220;
      c.dialStops          = 3;
      c.dialLevel          = DialLevel::HOMOPHONES;
      c.dialHoldMs         = 850;
      c.morseLevel         = MorseLevel::REPLY_CODE;
      c.morseUnitMs        = 240;
      c.morseTxDashMs      = 240;
      c.morseSubmitPauseMs = 1800;
      c.stroopRounds       = 4;
      c.stroopLevel        = StroopLevel::STANDARD;
      c.voiceLevel         = VoiceLevel::STANDARD;
      c.labUseFlags        = true;
      c.labStrikeParityTwist = false;
      c.slidersUseFlags    = false;
      c.sliderSpeed        = 52.0f;
      break;

    case DifficultyId::HARD:
      c.id                 = 2;
      c.name               = "HARD";
      c.initialTimeMs      = 4u * 60u * 1000u;
      c.maxStrikes         = 3;
      c.strikeTimeMult     = 0.25f;
      c.imuSafeRateDegS    = 18.0f;
      c.imuHeatGainScale   = 9.0f;
      c.imuHeatDecayPerS   = 13.0f;
      c.patchLevel         = PatchLevel::FULL_ERRATA;
      c.simonRounds        = 6;
      c.simonGlyphStart    = 16;
      c.simonGlyphPool     = 40;
      c.simonInvertPhase   = true;
      c.simonFlashOnMs     = 320;
      c.simonFlashGapMs    = 180;
      c.dialStops          = 3;
      c.dialLevel          = DialLevel::HOMOPHONES_NET_FLIP;
      c.dialHoldMs         = 850;
      c.morseLevel         = MorseLevel::COLOR_SHIFT;
      c.morseUnitMs        = 185;
      c.morseTxDashMs      = 220;
      c.morseSubmitPauseMs = 1500;
      c.stroopRounds       = 5;
      c.stroopLevel        = StroopLevel::HARD_PAR_MIRROR;
      c.voiceLevel         = VoiceLevel::USB_REVERSE;
      c.labUseFlags        = true;
      c.labStrikeParityTwist = true;
      c.slidersUseFlags    = true;
      c.sliderSpeed        = 74.0f;
      break;
  }
  return c;
}

constexpr DifficultyConfig DIFFICULTY_PROFILES[3] = {
  makeDifficultyProfile(DifficultyId::TUTORIAL),
  makeDifficultyProfile(DifficultyId::NORMAL),
  makeDifficultyProfile(DifficultyId::HARD),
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
  BOOT_FAULT   = 4,
};

enum class StageId : uint8_t {
  PATCH       = 0,
  SIMON       = 1,
  SAFE        = 2,
  LABYRINTH   = 3,
  MORSE       = 4,
  SLIDERS     = 5,
  KEYPAD      = 6,
  VOICE_PIN   = 7,
  HIERO_SIMON = 8,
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
  int8_t fromPin; // 0..5 = TX-0..TX-5, 6..11 = RX-A..RX-F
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
  uint8_t normalDual[3];   // For simultaneous flashes: { R+Y, R+B, Y+B }
  uint8_t invertedDual[3]; // For simultaneous flashes when PHASE: INVERTED
};

constexpr SimonGlyphDef SIMON_GLYPHS[56] = {
  // Core 6 glyphs (TUTORIAL: 0..5, HARD: 0..15)
  {  0, "RETICLE",   { 2, 0, 1 }, { 1, 2, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  1, "PRISM",     { 1, 2, 0 }, { 2, 1, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  2, "TRIDENT",   { 2, 1, 0 }, { 0, 2, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  3, "HOURGLASS", { 0, 2, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  4, "COIL",      { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  5, "ORBIT",     { 0, 1, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  // 10 Extended glyphs (HARD pool: 0..15)
  {  6, "ANVIL",     { 1, 2, 0 }, { 0, 2, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  7, "RADAR",     { 0, 2, 1 }, { 2, 1, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  8, "SHIELD",    { 2, 0, 1 }, { 0, 1, 2 }, { 2, 1, 0 }, { 0, 2, 1 } },
  {  9, "CROWN",     { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 10, "ANCHOR",    { 2, 1, 0 }, { 1, 2, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 11, "EYE",       { 0, 1, 2 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 12, "KEYHOLE",   { 1, 2, 0 }, { 2, 1, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 13, "BOLT",      { 2, 0, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 14, "COMPASS",   { 0, 2, 1 }, { 1, 2, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 15, "TUNING",    { 1, 0, 2 }, { 0, 2, 1 }, { 2, 1, 0 }, { 0, 2, 1 } },
  // 20 NORMAL glyphs (game-icons abstract set, pool: 16..35) with per-glyph randomized dual mappings
  { 16, "ABS-019",   { 2, 0, 1 }, { 1, 2, 0 }, { 0, 1, 2 }, { 2, 0, 1 } },
  { 17, "ABS-008",   { 1, 2, 0 }, { 2, 1, 0 }, { 1, 2, 0 }, { 2, 1, 0 } },
  { 18, "ABS-009",   { 2, 1, 0 }, { 0, 2, 1 }, { 2, 0, 1 }, { 1, 0, 2 } },
  { 19, "ABS-042",   { 0, 2, 1 }, { 1, 0, 2 }, { 0, 1, 2 }, { 1, 2, 0 } },
  { 20, "ABS-041",   { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 2, 0, 1 } },
  { 21, "ABS-030",   { 0, 1, 2 }, { 2, 0, 1 }, { 0, 2, 1 }, { 0, 1, 2 } },
  { 22, "ABS-031",   { 1, 2, 0 }, { 0, 2, 1 }, { 2, 0, 1 }, { 0, 1, 2 } },
  { 23, "ABS-033",   { 0, 2, 1 }, { 2, 1, 0 }, { 0, 2, 1 }, { 0, 1, 2 } },
  { 24, "ABS-034",   { 2, 0, 1 }, { 0, 1, 2 }, { 0, 2, 1 }, { 1, 2, 0 } },
  { 25, "ABS-023",   { 1, 0, 2 }, { 2, 0, 1 }, { 1, 0, 2 }, { 2, 1, 0 } },
  { 26, "ABS-024",   { 2, 1, 0 }, { 1, 2, 0 }, { 0, 2, 1 }, { 2, 1, 0 } },
  { 27, "ABS-010",   { 0, 1, 2 }, { 1, 0, 2 }, { 2, 0, 1 }, { 0, 2, 1 } },
  { 28, "ABS-016",   { 1, 2, 0 }, { 2, 1, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 29, "ABS-083",   { 2, 0, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 1, 0, 2 } },
  { 30, "ABS-058",   { 0, 2, 1 }, { 1, 2, 0 }, { 0, 2, 1 }, { 1, 0, 2 } },
  { 31, "ABS-043",   { 1, 0, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 2, 1, 0 } },
  { 32, "ABS-001",   { 2, 1, 0 }, { 0, 1, 2 }, { 2, 0, 1 }, { 2, 1, 0 } },
  { 33, "ABS-003",   { 0, 1, 2 }, { 2, 1, 0 }, { 0, 1, 2 }, { 1, 0, 2 } },
  { 34, "ABS-053",   { 1, 2, 0 }, { 0, 1, 2 }, { 1, 0, 2 }, { 2, 1, 0 } },
  { 35, "ABS-095",   { 2, 0, 1 }, { 1, 2, 0 }, { 0, 1, 2 }, { 1, 0, 2 } },
  // 20 HARD extension glyphs (combined with NORMAL for HARD pool: 16..55)
  { 36, "CLOVER",       { 1, 2, 0 }, { 0, 1, 2 }, { 1, 0, 2 }, { 0, 2, 1 } },
  { 37, "CLOVER_SPIKE", { 1, 0, 2 }, { 0, 2, 1 }, { 2, 1, 0 }, { 0, 1, 2 } },
  { 38, "CONVERGENCE_", { 1, 0, 2 }, { 2, 1, 0 }, { 1, 0, 2 }, { 0, 1, 2 } },
  { 39, "CONTRACT",     { 1, 2, 0 }, { 2, 0, 1 }, { 1, 2, 0 }, { 0, 1, 2 } },
  { 40, "DEATH_JUICE",  { 0, 2, 1 }, { 2, 1, 0 }, { 2, 1, 0 }, { 0, 2, 1 } },
  { 41, "DEATH_SKULL",  { 2, 0, 1 }, { 0, 2, 1 }, { 1, 0, 2 }, { 2, 0, 1 } },
  { 42, "DIAMONDS_SMI", { 2, 1, 0 }, { 1, 0, 2 }, { 1, 2, 0 }, { 0, 2, 1 } },
  { 43, "DEVIL_MASK",   { 1, 2, 0 }, { 0, 1, 2 }, { 2, 0, 1 }, { 0, 2, 1 } },
  { 44, "DEAD_HEAD",    { 1, 2, 0 }, { 0, 2, 1 }, { 2, 0, 1 }, { 1, 0, 2 } },
  { 45, "DIABLO_SKULL", { 2, 1, 0 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } },
  { 46, "DESERT_SKULL", { 1, 0, 2 }, { 0, 2, 1 }, { 0, 1, 2 }, { 2, 0, 1 } },
  { 47, "DRIPPING_BLA", { 0, 1, 2 }, { 0, 2, 1 }, { 2, 1, 0 }, { 1, 0, 2 } },
  { 48, "DRIPPING_GOO", { 2, 0, 1 }, { 1, 0, 2 }, { 0, 2, 1 }, { 2, 1, 0 } },
  { 49, "DRIPPING_HON", { 0, 1, 2 }, { 1, 2, 0 }, { 2, 1, 0 }, { 1, 0, 2 } },
  { 50, "DRIPPING_KNI", { 0, 2, 1 }, { 1, 2, 0 }, { 1, 2, 0 }, { 1, 0, 2 } },
  { 51, "DRIPPING_STA", { 1, 0, 2 }, { 0, 2, 1 }, { 0, 2, 1 }, { 0, 1, 2 } },
  { 52, "DRIPPING_STO", { 2, 1, 0 }, { 2, 0, 1 }, { 1, 0, 2 }, { 2, 1, 0 } },
  { 53, "DROPLETS",     { 0, 1, 2 }, { 1, 2, 0 }, { 1, 2, 0 }, { 2, 1, 0 } },
  { 54, "FIREFLAKE",    { 2, 0, 1 }, { 2, 1, 0 }, { 2, 1, 0 }, { 1, 0, 2 } },
  { 55, "FLOWER_EMBLE", { 0, 2, 1 }, { 2, 0, 1 }, { 1, 0, 2 }, { 0, 2, 1 } },
};

// Optional Shortwave Numbers Station Table (32 alphabetical 3-word phrases -> 4-digit code)
// Grouped with shared 1st and 2nd words so the first word never uniquely reveals the code.
struct NatoPhraseDef {
  char words[3];
  const char* code;
};

constexpr uint8_t NATO_PHRASE_COUNT = 32;
constexpr NatoPhraseDef NATO_PHRASES[NATO_PHRASE_COUNT] = {
  { { 'A','D','E' }, "4821" }, // Alpha - Delta - Echo
  { { 'A','D','N' }, "9146" }, // Alpha - Delta - November
  { { 'A','S','T' }, "7309" }, // Alpha - Sierra - Tango
  { { 'A','S','V' }, "1954" }, // Alpha - Sierra - Victor
  { { 'B','K','T' }, "6042" }, // Bravo - Kilo - Tango
  { { 'B','K','Z' }, "2718" }, // Bravo - Kilo - Zulu
  { { 'B','M','R' }, "5283" }, // Bravo - Mike - Romeo
  { { 'C','H','O' }, "8530" }, // Charlie - Hotel - Oscar
  { { 'C','H','W' }, "3672" }, // Charlie - Hotel - Whiskey
  { { 'C','M','R' }, "3196" }, // Charlie - Mike - Romeo
  { { 'D','E','L' }, "7054" }, // Delta - Echo - Lima
  { { 'D','E','U' }, "5407" }, // Delta - Echo - Uniform
  { { 'D','G','K' }, "1429" }, // Delta - Golf - Kilo
  { { 'F','G','L' }, "9263" }, // Foxtrot - Golf - Lima
  { { 'F','G','M' }, "4738" }, // Foxtrot - Golf - Mike
  { { 'F','H','W' }, "0685" }, // Foxtrot - Hotel - Whiskey
  { { 'I','J','K' }, "3849" }, // India - Juliet - Kilo
  { { 'I','J','P' }, "6512" }, // India - Juliet - Papa
  { { 'I','N','S' }, "0924" }, // India - November - Sierra
  { { 'L','M','N' }, "7120" }, // Lima - Mike - November
  { { 'L','M','Q' }, "2847" }, // Lima - Mike - Quebec
  { { 'L','P','T' }, "8395" }, // Lima - Papa - Tango
  { { 'O','P','Q' }, "4591" }, // Oscar - Papa - Quebec
  { { 'O','P','S' }, "1260" }, // Oscar - Papa - Sierra
  { { 'R','S','U' }, "6374" }, // Romeo - Sierra - Uniform
  { { 'R','S','W' }, "9081" }, // Romeo - Sierra - Whiskey
  { { 'R','T','V' }, "5713" }, // Romeo - Tango - Victor
  { { 'V','W','X' }, "8015" }, // Victor - Whiskey - X-Ray
  { { 'V','W','Z' }, "3406" }, // Victor - Whiskey - Zulu
  { { 'Y','Z','A' }, "2468" }, // Yankee - Zulu - Alpha
  { { 'Y','Z','F' }, "7952" }, // Yankee - Zulu - Foxtrot
  { { 'Y','Z','N' }, "0317" }, // Yankee - Zulu - November
};

struct SafeWordDef {
  const char* word;
  int8_t dir;       // +1 CW, -1 CCW
  bool isDelta;     // false=ABS, true=DELTA
  uint8_t val;
};

constexpr SafeWordDef SAFE_WORDS_TUTORIAL[8] = {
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
  const char* pattern;    // Display spaced dots/dashes (transmitted code shown under word on screen)
  const char* rawDots;    // Concatenated match string
  char        easyLetter; // Unique single-letter beacon for TUTORIAL mode
};

constexpr uint8_t MORSE_WORD_COUNT = 24;
constexpr MorseWordDef MORSE_GRID_WORDS[MORSE_WORD_COUNT] = {
  // Original 9 (unique easyLetter values, used as the TUTORIAL pool)
  { "BOX", "AT", ".- -",     ".--",     'B' },
  { "SKY", "IN", ".. -.",    "..-.",    'S' },
  { "ARM", "ME", "-- .",     "--.",     'A' },
  { "KEY", "NO", "-. ---",   "-.---",   'K' },
  { "PIN", "UP", "..- .--.", "..-.--.", 'P' },
  { "RED", "ON", "--- -.",   "----.",   'R' },
  { "HOT", "IT", ".. -",     "..-",     'H' },
  { "RUN", "GO", "--. ---",  "--.---",  'U' },
  { "SET", "HI", ".... ..",  "......",  'T' },
  // 15 additional words with overlapping 1st and 2nd letters for NORMAL / HARD
  { "BAT", "TE", "- .",      "-.",      ' ' },
  { "BUS", "AD", ".- -..",   ".--..",   ' ' },
  { "BAD", "MA", "-- .-",    "--.-",    ' ' },
  { "SUN", "ET", ". -",      ".-",      ' ' },
  { "SEA", "EN", ". -.",     ".-.",     ' ' },
  { "ANT", "IS", ".. ...",   ".....",   ' ' },
  { "ARC", "IN", ".. -.",    "..-.",    ' ' },
  { "KIT", "ER", ". .-.",    "..-.",    ' ' },
  { "PEN", "TO", "- ---",    "----",    ' ' },
  { "POT", "ME", "-- .",     "--.",     ' ' },
  { "PIE", "TA", "- .-",     "-.-",     ' ' },
  { "RAW", "NE", "-. .",     "-..",     ' ' },
  { "RUG", "ON", "--- -.",   "----.",   ' ' },
  { "HAT", "NA", "-. .-",    "-..-",    ' ' },
  { "HIT", "SE", "... .",    "....",    ' ' },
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

struct LabHoleDef { uint8_t n; float x; float y; };
struct LabWallDef { float x; float y; float w; float h; };
struct LabBoardDef { char code; uint8_t wallCount; LabWallDef walls[4]; };

constexpr float LAB_FIELD_X = 8.0f;
constexpr float LAB_FIELD_Y = 40.0f;
constexpr float LAB_FIELD_W = 304.0f;
constexpr float LAB_FIELD_H = 192.0f;
constexpr float LAB_BALL_R  = 7.0f;
constexpr float LAB_HOLE_R  = 11.0f;
constexpr float LAB_START_X = 18.0f;
constexpr float LAB_START_Y = 118.0f;
constexpr float LAB_ACCEL_PX_S2 = 1000.0f;
constexpr float LAB_MAX_TILT_DEG = 30.0f;
constexpr float LAB_MAX_SPEED_PX_S = 250.0f;
constexpr float LAB_FRICTION_PER_S = 1.9f;
constexpr float LAB_BOUNCE_REST = 0.42f;
constexpr float LAB_CAPTURE_SPEED_PX_S = 260.0f;
constexpr uint32_t LAB_DROP_ANIM_MS = 520;
constexpr uint8_t LAB_COURSE_BASE_HOLE[4] = { 3, 7, 1, 5 }; // MK2=A..MK5=D

constexpr LabHoleDef LAB_HOLES[9] = {
  { 1,  48.0f,  70.0f }, { 2, 160.0f,  58.0f }, { 3, 268.0f,  72.0f },
  { 4,  86.0f, 138.0f }, { 5, 198.0f, 132.0f }, { 6, 280.0f, 140.0f },
  { 7,  56.0f, 206.0f }, { 8, 166.0f, 200.0f }, { 9, 262.0f, 202.0f },
};

constexpr LabBoardDef LAB_BOARDS[4] = {
  { 'A', 4, { {136, 40, 7, 74}, {136, 162, 7, 70}, {224, 122, 7, 110}, { 60, 100, 7, 60} } },
  { 'B', 3, { {128, 40, 7, 96}, {128, 180, 7, 52}, {220, 116, 66, 7},  {  0,   0, 0,  0} } },
  { 'C', 4, { { 70, 96, 90, 7}, {218,  40, 7, 96}, {218, 160, 7, 72},  {130, 168, 7, 64} } },
  { 'D', 4, { {104, 40, 7, 90}, {104, 170, 7, 62}, {190, 108, 110, 7}, {236,  40, 7, 36} } },
};

constexpr int SLIDER_TRACK_W = 52;
constexpr int SLIDER_TOP_Y = 44;
constexpr int SLIDER_BOT_Y = 228;
constexpr int SLIDER_ZONES = 5;
constexpr int SLIDER_TOUCH_MARGIN_PX = 14;
constexpr float SLIDER_SPEED_MULTS[3] = { 0.82f, 1.0f, 1.22f };

// Egyptian Hieroglyph Simon (2x2 touchscreen grid, 3 cartouche sets of 4 distinct glyphs)
// Glyph indices match HIERO_BMPS[0..11] in src/hal/hiero_bitmaps.h
struct HieroSetDef {
  const char* name;
  uint8_t glyphs[4]; // Indices into HIERO_BMPS[0..11]
  uint8_t mapA[4];   // Bijection: flashed slot-in-set -> tap slot-in-set (Col A)
  uint8_t mapB[4];   // Bijection: flashed slot-in-set -> tap slot-in-set (Col B, SER+)
};

constexpr HieroSetDef HIERO_SETS[3] = {
  { "SUN",    { 0, 4,  6, 10 }, { 2, 3, 1, 0 }, { 3, 2, 0, 1 } },
  { "RIVER",  { 1, 2,  7, 11 }, { 1, 3, 0, 2 }, { 2, 0, 3, 1 } },
  { "TEMPLE", { 3, 5,  8,  9 }, { 3, 2, 1, 0 }, { 1, 3, 0, 2 } },
};

// ============================================================================
// Avalanche-mixed 32-bit PRNG (eliminates correlated seeds & modulo bias)
// ============================================================================
struct XorShift32 {
  uint32_t state;
  explicit XorShift32(uint32_t seed) {
    uint32_t z = (seed ? seed : 0x13579bdfu) + 0x9e3779b9u;
    z = (z ^ (z >> 16)) * 0x85ebca6bu;
    z = (z ^ (z >> 13)) * 0xc2b2ae35u;
    z = z ^ (z >> 16);
    state = z ? z : 0x6d2b79f5u;
  }

  uint32_t nextU32() {
    uint32_t x = state;
    x ^= (x << 13);
    x ^= (x >> 17);
    x ^= (x << 5);
    state = x;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
  }

  uint32_t range(uint32_t minInc, uint32_t maxExc) {
    const uint32_t span = maxExc - minInc;
    if (span <= 1u) return minInc;
    return minInc + static_cast<uint32_t>((static_cast<uint64_t>(nextU32()) * span) >> 32);
  }
};

// ============================================================================
// Hardware Abstraction Layer I/O Contracts (Fixed-Size, Zero Heap)
// ============================================================================
struct StroopBox {
  char key;
  uint8_t colorId;
};

struct BombInputs {
  bool lidClosed = true;
  float ambientLightLux = 0.0f;
  float micLevel = 0.0f;

  // BMI270 IMU
  float tiltDeg = 0.0f;
  float angularRateDegS = 0.0f;
  float tiltPitchDeg = 0.0f; // Forward/back tilt for Labyrinth (+Y = down screen)
  float tiltRollDeg  = 0.0f; // Left/right tilt for Labyrinth (+X = right screen)

  // CoreS3 touchscreen tap (for Sliders)
  bool coreTouchTapped = false;
  int16_t coreTouchX = 0;
  int16_t coreTouchY = 0;

  // 3x Simon LED Buttons (EXT.IO2 0x46 IO0..2)
  bool simonBtnDown[3] = { false, false, false };
  bool simonBtnPressed[3] = { false, false, false };

  // Rotary Encoder (EXT.IO2 0x45 IO0..1)
  int8_t encoderDelta = 0;

  // FH206 2x6 Patchboard continuity bridges (starts empty, up to 6 bridges)
  PatchBridge patchBridges[6] = {};
  uint8_t patchBridgeCount = 0;
  bool hasPatchAdded = false;
  PatchBridge patchAdded = { -1, -1 };
  bool hasPatchRemoved = false;
  PatchBridge patchRemoved = { -1, -1 };

  // Morse TX Mechanical Switch (EXT.IO2 0x46 IO3)
  bool morseBtnDown = false;
  bool morseQuickTap = false;

  // 12-Key Capacitive Touch Keypad (Port C UART) — 0 if none pressed this tick
  char keypadKeyPressed = 0;

  void clearEdges() {
    simonBtnPressed[0] = simonBtnPressed[1] = simonBtnPressed[2] = false;
    encoderDelta = 0;
    hasPatchAdded = false;
    hasPatchRemoved = false;
    morseQuickTap = false;
    keypadKeyPressed = 0;
    coreTouchTapped = false;
  }
};

struct BottomOledState {
  char modelLot[12] = {};
  uint8_t featureMask = 0;
  uint32_t barcodeBits = 0;
  uint8_t difficulty = 1; // 0=TUTORIAL, 1=NORMAL, 2=HARD (rendered as 1/2/3 subtle dots in corner)
  bool visible = false;
};

struct CoreDisplayState {
  GamePhase phase = GamePhase::ARMED_CLOSED;
  StageId stage = StageId::PATCH;
  uint8_t difficulty = 1;
  uint32_t transitionMs = 0;
  uint32_t faultFlashMs = 0;
  char faultText[32] = {};
  uint32_t elapsedMs = 0;
  uint8_t strikes = 0;

  // Diagnostic Bus (Patchbay)
  bool patchProbed = false;
  int8_t patchReadingId = -1;
  const char* patchReadingCode = "AWAITING PROBE";
  bool patchProbePulled = false;

  // Three-Phase Channel Handshake (Simon)
  uint8_t simonGlyphId = 0;
  bool simonPhaseInverted = false;
  uint8_t simonRound = 1;
  uint8_t simonMaxRound = 4;

  // Word Combination Dial (Safe)
  const char* safeWord = "";
  uint8_t safeStep = 0;
  uint8_t safeTotalSteps = 3;
  float safeHoldProgress = 0.0f;

  // Radio Signal Transceiver (Morse 3x3 Grid)
  MorseWordDef morseGrid[9] = {};
  bool morseShowRawDots = false;
  bool morseShowReplyCode = true;

  // Chromatic Override Keypad (Stroop)
  const char* stroopWord = "RED";
  uint8_t stroopInkId = 1;
  StroopBox stroopBoxes[4] = {};
  uint8_t stroopRound = 0;
  uint8_t stroopTotalRounds = 4;
  uint8_t stroopCornerMask = 0; // 0x01 = UL (swap word<->Color), 0x02 = UR (mirror slots)

  // Shortwave Numbers Station (Optional NATO Voice Tuner)
  uint8_t voiceTunedChan = 0;      // 0..23 -> 4.10 .. 8.70 MHz
  float voiceSignal = 0.0f;        // 0.0 (static) .. 1.0 (carrier lock)
  bool voiceLocked = false;
  bool voiceSpeaking = false;
  char voiceEntered[5] = {};
  uint8_t voiceEnteredLen = 0;

  // Tilt Labyrinth (IMU ball maze)
  float labBallX = LAB_START_X;
  float labBallY = LAB_START_Y;
  int8_t labDropHoleIdx = -1;
  uint32_t labDropMs = 0;
  uint32_t labResetFlashMs = 0;
  uint8_t labBoardId = 0;
  uint8_t labTargetHole = 1;
  bool labSolved = false;

  // Ping-Pong Sliders (3 touchscreen tracks)
  float sliderPosNorm[3] = { 0.22f, 0.55f, 0.86f };
  bool sliderLocked[3] = { false, false, false };
  uint32_t sliderFlashMs[3] = { 0, 0, 0 };
  uint8_t sliderFlashType[3] = { 0, 0, 0 }; // 1=lock green, 2=miss red
  uint8_t sliderTargets[3] = { 1, 1, 1 };
  uint8_t sliderZoneBase[3] = { 1, 1, 1 }; // Starting label displayed on top zone (5 consecutive numbers)
  uint8_t sliderBtnColor[3] = { 0, 1, 2 }; // Shuffled button idx (0=RED, 1=YEL, 2=BLU) per track

  // Egyptian Hieroglyph Simon (2x2 touch grid)
  uint8_t hieroSetId = 0;
  uint8_t hieroTileGlyph[4] = { 0, 4, 6, 10 }; // HIERO_BMPS index drawn in each 2x2 cell
  int8_t  hieroLitTile = -1;                   // 0..3 while flashing or tapped, -1 idle
  uint8_t hieroLitMode = 0;                    // 0=gold flash, 1=green ok, 2=red strike
  uint8_t hieroStage = 1;
  uint8_t hieroMaxStage = 3;
};

struct BombOutputs {
  char clockText[5] = "0500";
  bool clockColon = true;
  bool clockBlink = false;

  // Daisy-chained 15-LED strip on Port B G8:
  //   [0..4]  = 5-LED Fault Bar
  //   [5..14] = 10-LED Agitation Meter
  Rgb stripRgb[15] = {};

  float simonLed[3] = { 0, 0, 0 };
  float ringLed[24] = {};
  Rgb morseLedRgb = { 0, 0, 0 };
  Rgb morseBtnLedRgb = { 0, 0, 0 };

  BottomOledState bottomOled = {};
  CoreDisplayState coreDisplay = {};

  HapticEffect hapticCue = HapticEffect::NONE;
  SoundEffect soundCue = SoundEffect::NONE;

  // Shortwave Radio Receiver outputs (active during StageId::VOICE_PIN)
  bool radioActive = false;
  float radioSignal = 0.0f;        // 0.0..1.0 carrier strength
  uint8_t radioDist = 12;          // 0..12 clicks from target station
  bool radioDialMoved = false;     // 1-tick edge when encoder turned
  char voiceSpeakChar = 0;         // 'A'..'Z', '!' (squelch), '~' (interval chime)

  void clearTickCues() {
    hapticCue = HapticEffect::NONE;
    soundCue = SoundEffect::NONE;
    radioActive = false;
    radioDialMoved = false;
    voiceSpeakChar = 0;
  }
};

} // namespace bomb
