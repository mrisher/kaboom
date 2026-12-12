// ============================================================================
// sim/core/config.js — Mirrors future firmware/include/config.h
// Pure constants, CAD layout coordinates (mm), and TM-31 puzzle rule tables.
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
    MAX_STRIKES: 5,                 // 5-LED Strike Bar (4 faults + 5th = BOOM)
    STAGE_TRANSITION_MS: 450,       // Diegetic CRT glitch/re-sync between stages

    // Nitroglycerine IMU Guard thresholds (BMI270 — angle-independent!)
    IMU_SAFE_RATE_DEG_S: 45.0,      // < 45 deg/s is safe at ANY angle (0..180°)
    IMU_STRIKE_HEAT: 100.0,         // Agitation heat 0..100 (10 LEDs)
    IMU_HEAT_DECAY_PER_S: 28.0,     // Settle rate when held steady
    IMU_HEAT_GAIN_SCALE: 1.8,       // Agitation gained per (deg/s over limit) * s
    IMU_STRIKE_COOLDOWN_MS: 2500,   // Post-strike grace period
    OLED_PEEK_MIN_TILT_DEG: 50.0,   // Minimum flip/tilt angle to view bottom OLED

    // Simon timing (3 LED buttons: R=0, Y=1, B=2)
    SIMON_MAX_STAGE: 4,             // Sequence length 1 -> 2 -> 3 -> 4
    SIMON_FLASH_ON_MS: 420,
    SIMON_FLASH_GAP_MS: 220,
    SIMON_REPEAT_PAUSE_MS: 1600,

    // Safe Cracker (24-LED circular ring + detented rotary encoder)
    SAFE_STEPS: 24,
    SAFE_COMBO_LEN: 3,              // 3 alternating turns: CW -> CCW -> CW
    SAFE_HOLD_MS: 850,              // Hold on target number to lock tumbler

    // Morse code (8mm RGB LED beacon + Mech Keycap TX)
    MORSE_UNIT_MS: 240,             // 1 dit = 240 ms (dash = 3x, letter gap = 3x)
    MORSE_TX_DASH_THRESHOLD_MS: 280,// Press >= 280 ms counts as dash '-'
    MORSE_TX_LETTER_GAP_MS: 850,    // Release pause to finish letter
    MORSE_TX_WORD_GAP_MS: 1900,     // Release pause to clear stale buffer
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
    patch:     { x:   7.0, y: -10.0, w: 15.8, h:  5.5, pitch: 2.54, cols: 6, rows: 2 },
    morseLed:  { x: -13.8, y: -46.0, d:  8.4 },
    morseBtn:  { x:  13.7, y: -46.0, w: 18.6, h: 18.6 },
    keypad:    { x:  72.0, y: -32.0, w: 54.0, h: 75.0 },
  };

  // Game Phases & Sequential Stages (mirror C++ enum class)
  const GamePhase = Object.freeze({
    ARMED_CLOSED: 0,
    RUNNING:      1,
    DEFUSED:      2,
    EXPLODED:     3,
  });

  const StageId = Object.freeze({
    PATCH:  0, // Stage 1: Empty FH206 2x6 bus shunt & bypass patching
    SIMON:  1, // Stage 2: Weird CoreS3 glyph -> Simon R/Y/B sequence
    SAFE:   2, // Stage 3: 24-LED Rotary Safe Cracker + seismic scope
    MORSE:  3, // Stage 4: Morse beacon + RF trace TX reply
    KEYPAD: 4, // Stage 5: Final 4-digit override PIN
  });

  const HapticEffect = Object.freeze({
    NONE:        0,
    DETENT_TICK: 1, // Crisp safe dial click (DRV2605L effect #1)
    BUTTON_TAP:  2, // Light confirmation / soft relay (effect #10)
    RELAY_CLACK: 3, // Heavy stage transition relay (effect #14)
    WARNING:     4, // Nitro warning buzz (effect #47)
    STRIKE:      5, // Strong fault rumble (effect #16)
    HEARTBEAT:   6, // Low-time heartbeat (< 30s)
  });

  const SoundEffect = Object.freeze({
    NONE:        0,
    ARM_OPEN:    1,
    TICK:        2,
    DETENT:      3,
    SIMON_R:     4,
    SIMON_Y:     5,
    SIMON_B:     6,
    KEY_BEEP:    7,
    MORSE_TONE:  8,
    RELAY_SOFT:  9,
    RELAY_STAGE: 10,
    STRIKE:      11,
    DEFUSED:     12,
    EXPLODED:    13,
  });

  // 6 Cryptic Schematic Glyphs displayed on CoreS3 during Stage 2 (Simon)
  // Defuser verbally describes the glyph to Expert -> selects translation table!
  // Each table maps flash color [R=0, Y=1, B=2] -> press color for even/odd strikes
  const SIMON_GLYPHS = [
    {
      id: 0,
      code: 'RETICLE',
      desc: 'Circle with crosshair + center dot',
      even: [2, 0, 1], // R->B, Y->R, B->Y
      odd:  [1, 2, 0], // R->Y, Y->B, B->R
    },
    {
      id: 1,
      code: 'PRISM',
      desc: 'Up-triangle with vertical split & top dot',
      even: [1, 2, 0], // R->Y, Y->B, B->R
      odd:  [2, 1, 0], // R->B, Y->Y, B->R
    },
    {
      id: 2,
      code: 'TRIDENT',
      desc: 'Three-prong fork over horizontal bar',
      even: [2, 1, 0], // R->B, Y->Y, B->R
      odd:  [0, 2, 1], // R->R, Y->B, B->Y
    },
    {
      id: 3,
      code: 'HOURGLASS',
      desc: 'Two mirrored triangles meeting at center',
      even: [0, 2, 1], // R->R, Y->B, B->Y
      odd:  [1, 0, 2], // R->Y, Y->R, B->B
    },
    {
      id: 4,
      code: 'COIL',
      desc: 'Diamond enclosing horizontal wave line',
      even: [1, 0, 2], // R->Y, Y->R, B->B
      odd:  [2, 0, 1], // R->B, Y->R, B->Y
    },
    {
      id: 5,
      code: 'ORBIT',
      desc: 'Slashed circle with two opposite corner dots',
      even: [0, 1, 2], // R->R, Y->Y, B->B (direct!)
      odd:  [2, 0, 1], // R->B, Y->R, B->Y
    },
  ];

  // Morse dictionary: beacon word -> 2-letter reply code + PIN #4 digit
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

  // Bottom OLED Subsystem Flags (bitmask mirrors uint8_t in C++)
  const FeatureFlag = Object.freeze({
    SER: 1 << 0, // Serial Telemetry
    PAR: 1 << 1, // Parallel Bus
    USB: 1 << 2, // Service USB
    NET: 1 << 3, // Network Module (Errata 7.4: mirrored header!)
  });

  // Visual jumper colors for the browser simulator (electrically plain bridges!)
  const JUMPER_COLORS = ['#f97316', '#38bdf8', '#facc15', '#a855f7'];

  BombSim.TICK_MS = TICK_MS;
  BombSim.GAME_CONFIG = GAME_CONFIG;
  BombSim.CAD_LAYOUT = CAD_LAYOUT;
  BombSim.GamePhase = GamePhase;
  BombSim.StageId = StageId;
  BombSim.HapticEffect = HapticEffect;
  BombSim.SoundEffect = SoundEffect;
  BombSim.SIMON_GLYPHS = SIMON_GLYPHS;
  BombSim.MORSE_TABLE = MORSE_TABLE;
  BombSim.MORSE_ALPHA = MORSE_ALPHA;
  BombSim.FeatureFlag = FeatureFlag;
  BombSim.JUMPER_COLORS = JUMPER_COLORS;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
