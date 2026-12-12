// ============================================================================
// sim/core/config.js — Mirrors future firmware/include/config.h
// Pure constants, CAD layout coordinates (mm), and puzzle rule tables.
// Zero DOM dependencies.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  // Fixed simulation tick (50 Hz = 20 ms, identical to CoreS3 main loop)
  const TICK_MS = 20;

  // Game rules & timing defaults
  const GAME_CONFIG = {
    INITIAL_TIME_MS: 5 * 60 * 1000, // 05:00 countdown
    MAX_STRIKES: 3,

    // IMU Guard thresholds (BMI270)
    IMU_SAFE_RATE_DEG_S: 45.0,      // < 45 deg/s is safe
    IMU_STRIKE_HEAT: 100.0,         // Instability heat 0..100 (10 LEDs)
    IMU_HEAT_DECAY_PER_S: 28.0,     // Cool-down rate when steady
    IMU_HEAT_GAIN_SCALE: 1.8,       // Heat gained per (deg/s over limit) * s
    IMU_STRIKE_COOLDOWN_MS: 2500,   // Grace period after an IMU strike
    OLED_PEEK_MIN_TILT_DEG: 50.0,   // Minimum careful tilt to read bottom OLED

    // Simon timing (3 LED buttons: R=0, Y=1, B=2)
    SIMON_MAX_STAGE: 4,             // Sequence length 1 -> 2 -> 3 -> 4
    SIMON_FLASH_ON_MS: 420,
    SIMON_FLASH_GAP_MS: 220,
    SIMON_REPEAT_PAUSE_MS: 1600,

    // Safe Cracker (24-LED circular ring + detented rotary encoder)
    SAFE_STEPS: 24,
    SAFE_COMBO_LEN: 3,              // 3 alternating turns: CW -> CCW -> CW
    SAFE_HOLD_MS: 850,              // Hold on target number to lock in

    // Morse code (8mm RGB LED beacon + Mech Keycap TX)
    MORSE_UNIT_MS: 240,             // 1 dit = 240 ms (dash = 3x, letter gap = 3x)
    MORSE_TX_DASH_THRESHOLD_MS: 280,// Press >= 280 ms counts as dash '-'
    MORSE_TX_LETTER_GAP_MS: 850,    // Release pause to finish letter
    MORSE_TX_WORD_GAP_MS: 1900,     // Release pause to submit reply
  };

  // Exact CAD coordinates (mm from faceplate center) matching bomb_box.scad
  const CAD_LAYOUT = {
    PNG_W: 1400,
    PNG_H: 1000,
    CENTER_X_PX: 700.0,
    CENTER_Y_PX: 500.0,
    PX_PER_MM: 5.461,

    clock:     { x: -68.0, y:  66.0, w: 30.4, h: 14.4 },
    cores3:    { x: -66.0, y:  20.0, w: 52.0, h: 52.0 },
    dial:      { x: -66.0, y: -44.0, ringR: 19.0, knobD: 22.0 },
    led5:      { x: -17.0, y:  67.0, w: 30.8, h:  8.6, count: 5 },
    led10:     { x:  53.0, y:  67.0, w: 72.4, h: 10.4, count: 10 },
    simonBtns: [
      { id: 0, name: 'RED',    color: '#ef4444', x: 16.0, y: 37.0, w: 13.4, h: 13.4 },
      { id: 1, name: 'YELLOW', color: '#facc15', x: 48.0, y: 37.0, w: 13.4, h: 13.4 },
      { id: 2, name: 'BLUE',   color: '#3b82f6', x: 80.0, y: 37.0, w: 13.4, h: 13.4 },
    ],
    patch:     { x:   5.0, y: -10.0, w: 15.8, h:  5.5, pitch: 2.54, cols: 6, rows: 2 },
    morseLed:  { x: -13.3, y: -46.0, d:  8.4 },
    morseBtn:  { x:  13.2, y: -46.0, w: 18.6, h: 18.6 },
    keypad:    { x:  72.0, y: -32.0, w: 54.0, h: 75.0 },
  };

  // Game & Module Enums (mirror C++ enum class)
  const GamePhase = Object.freeze({
    ARMED_CLOSED: 0, // Lid closed — waiting for lid open (reed switch + light)
    RUNNING:      1, // Active countdown
    DEFUSED:      2, // All modules solved!
    EXPLODED:     3, // Timer hit 00:00 or strikes >= MAX_STRIKES
  });

  const ModuleId = Object.freeze({
    PATCH:  0,
    SIMON:  1,
    SAFE:   2,
    MORSE:  3,
    KEYPAD: 4,
  });

  const HapticEffect = Object.freeze({
    NONE:        0,
    DETENT_TICK: 1, // Crisp safe dial click (DRV2605L effect #1)
    BUTTON_TAP:  2, // Light confirmation (effect #10)
    MODULE_OK:   3, // Double-pulse success (effect #14)
    WARNING:     4, // IMU warning buzz (effect #47)
    STRIKE:      5, // Strong rumble (effect #16)
    HEARTBEAT:   6, // Low-time heartbeat (< 30s)
  });

  const SoundEffect = Object.freeze({
    NONE:       0,
    ARM_OPEN:   1,
    TICK:       2,
    DETENT:     3,
    SIMON_R:    4,
    SIMON_Y:    5,
    SIMON_B:    6,
    KEY_BEEP:   7,
    MORSE_TONE: 8,
    MODULE_OK:  9,
    STRIKE:     10,
    DEFUSED:    11,
    EXPLODED:   12,
  });

  // Morse dictionary: beacon word -> 2-letter reply code (short & fun to tap!) + PIN hint digit
  const MORSE_TABLE = [
    { word: 'BOMB', reply: 'OK', freq: '3.505', pinDigit: '4' },
    { word: 'WIRE', reply: 'GO', freq: '3.515', pinDigit: '7' },
    { word: 'SAFE', reply: 'UP', freq: '3.522', pinDigit: '2' },
    { word: 'TICK', reply: 'NO', freq: '3.535', pinDigit: '9' },
    { word: 'CODE', reply: 'HI', freq: '3.545', pinDigit: '5' },
    { word: 'ZERO', reply: 'IN', freq: '3.555', pinDigit: '1' },
  ];

  const MORSE_ALPHA = {
    A: '.-',   B: '-...', C: '-.-.', D: '-..',  E: '.',    F: '..-.',
    G: '--.',  H: '....', I: '..',   J: '.---', K: '-.-',  L: '.-..',
    M: '--',   N: '-.',   O: '---',  P: '.--.', Q: '--.-', R: '.-.',
    S: '...',  T: '-',    U: '..-',  V: '...-', W: '.--',  X: '-..-',
    Y: '-.--', Z: '--..',
  };

  // Port flags shown on bottom OLED (bitmask mirrors uint8_t in C++)
  const PortFlag = Object.freeze({
    PARALLEL: 1 << 0, // [PAR]
    SERIAL:   1 << 1, // [SER]
    USB:      1 << 2, // [USB]
    RJ45:     1 << 3, // [NET]
  });

  // Patch jumper wire colors
  const WIRE_COLORS = [
    { id: 0, name: 'RED',    hex: '#ef4444' },
    { id: 1, name: 'BLUE',   hex: '#3b82f6' },
    { id: 2, name: 'YELLOW', hex: '#facc15' },
    { id: 3, name: 'GREEN',  hex: '#22c55e' },
  ];

  BombSim.TICK_MS = TICK_MS;
  BombSim.GAME_CONFIG = GAME_CONFIG;
  BombSim.CAD_LAYOUT = CAD_LAYOUT;
  BombSim.GamePhase = GamePhase;
  BombSim.ModuleId = ModuleId;
  BombSim.HapticEffect = HapticEffect;
  BombSim.SoundEffect = SoundEffect;
  BombSim.MORSE_TABLE = MORSE_TABLE;
  BombSim.MORSE_ALPHA = MORSE_ALPHA;
  BombSim.PortFlag = PortFlag;
  BombSim.WIRE_COLORS = WIRE_COLORS;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
