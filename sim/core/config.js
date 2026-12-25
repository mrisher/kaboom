// ============================================================================
// sim/core/config.js — Mirrors future firmware/include/config.h
// Includes modular DIFFICULTY_PROFILES (TUTORIAL / NORMAL / HARD) for easy tuning.
// Zero DOM dependencies.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  const TICK_MS = 20; // 50 Hz fixed loop (identical to CoreS3 main loop)

  const DifficultyId = Object.freeze({
    TUTORIAL: 0,
    NORMAL: 1,
    HARD:   2,
  });

  // --------------------------------------------------------------------------
  // Modular Difficulty Profiles — mirrors C++ struct DifficultyConfig
  // Adjust any knob here to rebalance Easy / Normal / Hard independently!
  // --------------------------------------------------------------------------
  const DIFFICULTY_PROFILES = [
    // 0: TUTORIAL (First-timers / Kids)
    {
      id: 0,
      name: 'TUTORIAL',
      initialTimeMs: 7 * 60 * 1000,   // 07:00
      maxStrikes: 5,
      strikeTimeMult: 0.08,           // Gentle clock speedup per strike
      imuSafeRateDegS: 25.0,          // Forgiving flip speed
      imuHeatGainScale: 4.0,
      imuHeatDecayPerS: 20.0,

      // Stage 1: Patchbay (Live Multimeter Probing)
      patchAllowErrata1: false,       // No NET+ probe shift
      patchAllowErrata2: false,       // No SER+ leave/pull reversal
      patchAlwaysLeaveProbe: true,    // Always leave Probe #1 in

      // Stage 2: Simon (3-Phase Channel Handshake)
      simonMaxStage: 3,               // 3 rounds (1 -> 2 -> 3)
      simonGlyphPool: 6,
      simonStrikeInversion: false,    // Always NORMAL phase (no odd/even flip)
      simonFlashOnMs: 500,
      simonFlashGapMs: 260,

      // Stage 3: Safe Cracker
      safeTumblers: 2,                // 2 stops
      safeAllowDeltas: false,         // Absolute positions only
      safeUseHomophones: false,       // Distinct non-homophone words
      safeNetReversesDir: false,
      safeHoldMs: 700,

      // Stage 4: Morse (3x3 Grid + RGB Beacon)
      morseUnitMs: 320,               // Slower, super readable beacon
      morseTxDashMs: 280,             // Press >= 280 ms = dash
      morseSubmitPauseMs: 2000,       // Generous pause before auto-submitting
      morseUseColorOffset: false,     // Stay on Morsed word's own cell!
      morseAllowDoubleShift: false,
      morseShowRawDotsOnScreen: true, // Grid cells show exact dots/dashes (e.g. ". --")

      // Stage 5: Keypad (Stroop Override Test)
      stroopRounds: 3,
      stroopIncludeSymbols: false,    // Digits 1..4 only
      stroopParMirrorsSlots: false,
      stroopResetOnStrike: false,

      // Optional Stage 6: NATO Voice Dispatch
      voicePinEnabled: false,
      voiceUsbReversesPin: false,

      // Stage 4 Labyrinth: IMU tilt-ball maze
      labUseFlags: false,             // Ignore SER/PAR/USB/NET hole shifts (base hole only)
      labStrikeParityTwist: false,    // No odd-strike +1 hole twist

      // Stage 6: Sliders (ping-pong taps on CoreS3 touchscreen)
      slidersUseFlags: false,         // Serial rule ignores flag shifts on TUTORIAL
      sliderSpeed: 34,                // Ping-pong sweep speed (320-wide screen px/s)
    },

    // 1: NORMAL (Standard KTaNE)
    {
      id: 1,
      name: 'NORMAL',
      initialTimeMs: 5 * 60 * 1000,   // 05:00
      maxStrikes: 5,
      strikeTimeMult: 0.14,
      imuSafeRateDegS: 20.0,
      imuHeatGainScale: 6.5,
      imuHeatDecayPerS: 16.0,

      // Stage 1: Patchbay
      patchAllowErrata1: true,        // NET+ shifts Probe #1 right by 2 cols
      patchAllowErrata2: true,        // SER+ reverses Leave/Pull rule
      patchAlwaysLeaveProbe: false,

      // Stage 2: Simon
      simonMaxStage: 4,               // 4 rounds (1 -> 2 -> 3 -> 4)
      simonGlyphPool: 6,
      simonStrikeInversion: true,     // Odd strikes invert phase!
      simonFlashOnMs: 420,
      simonFlashGapMs: 220,

      // Stage 3: Safe Cracker
      safeTumblers: 3,                // 3 stops
      safeAllowDeltas: true,          // Mix of absolute & relative delta clicks
      safeUseHomophones: true,        // Homophones: TWO/TOO/TO/DO, etc.
      safeNetReversesDir: false,
      safeHoldMs: 850,

      // Stage 4: Morse
      morseUnitMs: 240,
      morseTxDashMs: 240,
      morseSubmitPauseMs: 1800,
      morseUseColorOffset: false,     // No color shift on Normal!
      morseAllowDoubleShift: false,
      morseShowRawDotsOnScreen: false,// Grid shows word + 2-letter reply code

      // Stage 5: Keypad (Stroop Override Test)
      stroopRounds: 4,
      stroopIncludeSymbols: true,     // Includes 0-9, *, # keys!
      stroopParMirrorsSlots: false,
      stroopResetOnStrike: false,

      // Optional Stage 6: NATO Voice Dispatch
      voicePinEnabled: true,
      voiceUsbReversesPin: false,

      // Stage 4 Labyrinth
      labUseFlags: true,
      labStrikeParityTwist: false,

      // Stage 6: Sliders
      slidersUseFlags: true,
      sliderSpeed: 52,
    },

    // 2: HARD (Veterans)
    {
      id: 2,
      name: 'HARD',
      initialTimeMs: 4 * 60 * 1000,   // 04:00
      maxStrikes: 3,                  // 3rd strike detonates!
      strikeTimeMult: 0.25,
      imuSafeRateDegS: 18.0,
      imuHeatGainScale: 9.0,
      imuHeatDecayPerS: 13.0,

      // Stage 1: Patchbay
      patchAllowErrata1: true,
      patchAllowErrata2: true,
      patchAlwaysLeaveProbe: false,

      // Stage 2: Simon
      simonMaxStage: 5,               // 5 rounds!
      simonGlyphPool: 16,             // Full 16-glyph HARD pool!
      simonStrikeInversion: true,
      simonFlashOnMs: 320,
      simonFlashGapMs: 180,

      // Stage 3: Safe Cracker
      safeTumblers: 3,
      safeAllowDeltas: true,
      safeUseHomophones: true,        // Homophones (NET+ flips CW <-> CCW!)
      safeNetReversesDir: true,       // NET+ flips CW <-> CCW!
      safeHoldMs: 850,

      // Stage 4: Morse
      morseUnitMs: 185,
      morseTxDashMs: 220,
      morseSubmitPauseMs: 1500,
      morseUseColorOffset: true,      // 1-cell LED color shift on Hard!
      morseAllowDoubleShift: false,
      morseShowRawDotsOnScreen: false,

      // Stage 5: Keypad (Stroop Override Test)
      stroopRounds: 5,
      stroopIncludeSymbols: true,
      stroopParMirrorsSlots: true,    // PAR+ mirrors Slots 1<->4, 2<->3!
      stroopResetOnStrike: true,      // Strike resets back to Round 1!

      // Optional Stage 6: NATO Voice Dispatch
      voicePinEnabled: true,
      voiceUsbReversesPin: true,      // USB+ reverses 4-digit PIN on HARD!

      // Stage 4 Labyrinth
      labUseFlags: true,
      labStrikeParityTwist: true,     // Odd strike count shifts hole +1 (wrap 1..9)!

      // Stage 6: Sliders
      slidersUseFlags: true,
      sliderSpeed: 74,
    },
  ];

  // Shared non-difficulty constants
  const GAME_CONFIG = {
    STAGE_TRANSITION_MS: 440,
    IMU_STRIKE_HEAT: 100.0,
    IMU_STRIKE_COOLDOWN_MS: 2500,
    OLED_PEEK_MIN_TILT_DEG: 50.0,
    SIMON_REPEAT_PAUSE_MS: 1500,
    SAFE_STEPS: 24,
    MORSE_DEBOUNCE_MS: 15, // Single 20 ms tick always registers as a valid dot!
  };

  // Exact CAD coordinates (mm from faceplate center) matching bomb_box.scad
  const CAD_LAYOUT = {
    PNG_W: 1400,
    PNG_H: 1000,
    CENTER_X_PX: 700.0,
    CENTER_Y_PX: 500.0,
    PX_PER_MM: 5.461,

    clock:     { x: -66.0, y:  56.8, w: 30.4, h: 14.4 },
    cores3:    { x: -66.0, y:  13.0, w: 52.0, h: 52.0 },
    dial:      { x: -66.0, y: -49.0, ringR: 19.0, knobD: 22.0 },
    led5:      { x:  -3.0, y:  60.5, w: 33.0, h:  8.6, count: 5 },
    led10:     { x:  60.75, y: 60.5, w: 76.5, h:  8.6, count: 10 },
    simonBtns: [
      { id: 0, name: 'RED',    color: '#ef4444', x: -12.8, y: 32.3, w: 13.4, h: 13.4 },
      { id: 1, name: 'YELLOW', color: '#facc15', x:  39.75, y: 32.3, w: 13.4, h: 13.4 },
      { id: 2, name: 'BLUE',   color: '#3b82f6', x:  92.3, y: 32.3, w: 13.4, h: 13.4 },
    ],
    patch:     { x:   7.0, y: -11.0, w: 15.8, h:  5.5, pitch: 2.54, cols: 6, rows: 2 },
    morseLed:  { x: -15.3, y: -46.0, d:  8.4 },
    morseBtn:  { x:  15.2, y: -46.0, w: 18.6, h: 18.6 },
    keypad:    { x:  72.0, y: -33.5, w: 54.0, h: 75.0 },
  };

  const GamePhase = Object.freeze({
    ARMED_CLOSED: 0,
    RUNNING:      1,
    DEFUSED:      2,
    EXPLODED:     3,
    BOOT_FAULT:   4,
  });

  const StageId = Object.freeze({
    PATCH:     0,
    SIMON:     1,
    SAFE:      2,
    LABYRINTH: 3, // IMU tilt-ball maze (physical whole-box tilt!)
    MORSE:     4,
    SLIDERS:   5, // 3 ping-pong tracks tapped on the CoreS3 touch screen
    KEYPAD:    6,
    VOICE_PIN: 7,
  });

  const HapticEffect = Object.freeze({
    NONE:        0,
    DETENT_TICK: 1,
    BUTTON_TAP:  2,
    RELAY_CLACK: 3,
    WARNING:     4,
    STRIKE:      5,
    HEARTBEAT:   6,
    DASH_TICK:   7, // Subtle haptic pulse when Morse hold crosses dot->dash!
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
    MORSE_DOT:   8,
    MORSE_DASH:  9,
    RELAY_SOFT:  10,
    RELAY_STAGE: 11,
    STRIKE:      12,
    DEFUSED:     13,
    EXPLODED:    14,
    HOLE_DROP:   15,   // Ball thunks into a labyrinth hole
    SLIDER_LOCK: 16,   // Ping-pong slider locks in its target zone
  });

  // Stage 1: Live Multimeter Bus Readings revealed once Probe #1 is plugged
  const PATCH_READINGS = [
    { id: 0, code: '48V SPIKE',   leaveDefault: true,  primary: [5, 11],  fallback: [0, 6]  }, // TX-5-RX-F (fb TX-0-RX-A)
    { id: 1, code: 'FLATLINE',    leaveDefault: false, primary: [0, 4],   fallback: [1, 5]  }, // TX-0-TX-4 (fb TX-1-TX-5)
    { id: 2, code: 'SQUARE SYNC', leaveDefault: true,  primary: [7, 10],  fallback: [6, 11] }, // RX-B-RX-E (fb RX-A-RX-F)
    { id: 3, code: 'PHASE DRIFT', leaveDefault: false, primary: [4, 6],   fallback: [3, 11] }, // TX-4-RX-A (fb TX-3-RX-F)
  ];

  // Stage 2: 16 Schematic Board Stamps (0..5 TUTORIAL/NORMAL, 0..15 HARD)
  const SIMON_GLYPHS = [
    { id:  0, code: 'RETICLE',   desc: 'Circle with crosshair + center dot',       normal: [2, 0, 1], inverted: [1, 2, 0] },
    { id:  1, code: 'PRISM',     desc: 'Up-triangle with vertical split & top dot', normal: [1, 2, 0], inverted: [2, 1, 0] },
    { id:  2, code: 'TRIDENT',   desc: 'Three-prong fork over horizontal bar',      normal: [2, 1, 0], inverted: [0, 2, 1] },
    { id:  3, code: 'HOURGLASS', desc: 'Mirrored triangles meeting at center',      normal: [0, 2, 1], inverted: [1, 0, 2] },
    { id:  4, code: 'COIL',      desc: 'Diamond enclosing horizontal wave',         normal: [1, 0, 2], inverted: [2, 0, 1] },
    { id:  5, code: 'ORBIT',     desc: 'Slashed circle with two corner dots',       normal: [0, 1, 2], inverted: [2, 0, 1] },
    // Extended 10 glyphs (HARD)
    { id:  6, code: 'ANVIL',     desc: 'Inverted trapezoid on pedestal + top dot',  normal: [1, 2, 0], inverted: [0, 2, 1] },
    { id:  7, code: 'RADAR',     desc: 'Concentric semi-arcs + sweep needle',       normal: [0, 2, 1], inverted: [2, 1, 0] },
    { id:  8, code: 'SHIELD',    desc: 'Pointed crest with crossbars',              normal: [2, 0, 1], inverted: [0, 1, 2] },
    { id:  9, code: 'CROWN',     desc: 'Three-peak crown over base bar',            normal: [1, 0, 2], inverted: [2, 0, 1] },
    { id: 10, code: 'ANCHOR',    desc: 'Shaft + top ring + crossbar + fluke arc',   normal: [2, 1, 0], inverted: [1, 2, 0] },
    { id: 11, code: 'EYE',       desc: 'Almond outline with iris & pupil dot',      normal: [0, 1, 2], inverted: [1, 0, 2] },
    { id: 12, code: 'KEYHOLE',   desc: 'Framed keyhole circle & tapered slot',      normal: [1, 2, 0], inverted: [2, 1, 0] },
    { id: 13, code: 'BOLT',      desc: 'Zigzag lightning flanked by two dots',      normal: [2, 0, 1], inverted: [1, 0, 2] },
    { id: 14, code: 'COMPASS',   desc: 'Four-point star with center dot',           normal: [0, 2, 1], inverted: [1, 2, 0] },
    { id: 15, code: 'TUNING',    desc: 'Tuning fork with twin resonance arcs',      normal: [1, 0, 2], inverted: [0, 2, 1] },
  ];

  // Optional Shortwave Numbers Station Table (16 alphabetical 3-word phrases -> 4-digit code)
  const NATO_PHRASES = [
    { words: ['A','D','E'], code: '4821' },
    { words: ['A','S','T'], code: '7309' },
    { words: ['A','S','V'], code: '1954' },
    { words: ['B','K','T'], code: '6042' },
    { words: ['B','K','Z'], code: '2718' },
    { words: ['C','H','O'], code: '8530' },
    { words: ['C','M','R'], code: '3196' },
    { words: ['D','E','U'], code: '5407' },
    { words: ['F','G','L'], code: '9263' },
    { words: ['F','H','W'], code: '0685' },
    { words: ['I','J','K'], code: '3849' },
    { words: ['L','M','N'], code: '7120' },
    { words: ['O','P','Q'], code: '4591' },
    { words: ['R','S','U'], code: '6374' },
    { words: ['V','W','X'], code: '8015' },
    { words: ['Y','Z','A'], code: '2468' },
  ];

  const NATO_WORD_NAMES = {
    A:'Alpha', B:'Bravo', C:'Charlie', D:'Delta', E:'Echo', F:'Foxtrot',
    G:'Golf', H:'Hotel', I:'India', J:'Juliet', K:'Kilo', L:'Lima',
    M:'Mike', N:'November', O:'Oscar', P:'Papa', Q:'Quebec', R:'Romeo',
    S:'Sierra', T:'Tango', U:'Uniform', V:'Victor', W:'Whiskey', X:'X-Ray',
    Y:'Yankee', Z:'Zulu',
  };

  // Stage 4: IMU Tilt Labyrinth — 9 numbered drop holes (1..9, Expert manual rule!).
  // Screen = diegetic 320x240 CoreS3 display; playfield x 8..312, y 40..232.
  // Boards A..D are selected by model series MK2..MK5; walls = [x, y, w, h] px.
  const LABYRINTH = {
    FIELD:  { x:  8, y: 40, w: 304, h: 192 },
    BALL_R: 7,
    HOLE_R: 11,
    BALL_START: { x: 18, y: 118 },
    ACCEL_PX_S2: 1000,        // At full 30° tilt
    MAX_TILT_DEG: 30,
    MAX_SPEED_PX_S: 250,
    FRICTION_PER_S: 1.9,      // Linear velocity damping
    BOUNCE_REST: 0.42,
    CAPTURE_SPEED_PX_S: 260,  // Must be going this slow to fall IN
    DROP_ANIM_MS: 520,

    HOLES: [
      { n: 1, x:  48, y:  70 },
      { n: 2, x: 160, y:  58 },
      { n: 3, x: 268, y:  72 },
      { n: 4, x:  86, y: 138 },
      { n: 5, x: 198, y: 132 },
      { n: 6, x: 280, y: 140 },
      { n: 7, x:  56, y: 206 },
      { n: 8, x: 166, y: 200 },
      { n: 9, x: 262, y: 202 },
    ],

    BOARDS: [
      { code: 'A', series: 'MK2',
        walls: [ [136, 40, 7, 74], [136, 162, 7, 70], [224, 122, 7, 110], [60, 100, 7, 60] ] },
      { code: 'B', series: 'MK3',
        walls: [ [128, 40, 7, 96], [128, 180, 7, 52], [220, 116, 66, 7] ] },
      { code: 'C', series: 'MK4',
        walls: [ [70, 96, 90, 7], [218, 40, 7, 96], [218, 160, 7, 72], [130, 168, 7, 64] ] },
      { code: 'D', series: 'MK5',
        walls: [ [104, 40, 7, 90], [104, 170, 7, 62], [190, 108, 110, 7], [236, 40, 7, 36] ] },
    ],

    // Expert manual rule — course base hole then serial/flag shifts (wrap 1..9):
    //   Course letter (MK2=A .. MK5=D) -> base hole; SER+ +1, PAR+ +2, USB+ +3, NET+ +4.
    COURSE_BASE_HOLE: [3, 7, 1, 5],
    FLAG_SHIFTS: { SER: 1, PAR: 2, USB: 3, NET: 4 },
  };

  // Stage 6: Sliders — 3 vertical ping-pong tracks tapped on the CoreS3 screen.
  // Numbers 1..5 top->bottom on each track; 3-digit code from bottom OLED (manual rule).
  const SLIDERS = {
    TRACK_W: 52,
    TOP_Y: 44,
    BOT_Y: 228,
    ZONES: 5,                    // Labeled 1 (top) .. 5 (bottom)
    TOUCH_MARGIN_PX: 14,         // Wider tappable band beside each track
    SPEED_MULTS: [0.82, 1.0, 1.22],
  };

  // Stage 3: Safe Cracker Word Tables (Homophones for Normal/Hard; Distinct for Easy)
  // mode: 'ABS' = go TO number 0..23; 'DELTA' = move N clicks from current stop!
  // dir: +1 = CW, -1 = CCW
  const SAFE_WORDS_TUTORIAL = [
    { word: 'ALPHA', dir:  1, mode: 'ABS', val: 6  },
    { word: 'BRAVO', dir: -1, mode: 'ABS', val: 18 },
    { word: 'DELTA', dir:  1, mode: 'ABS', val: 12 },
    { word: 'ECHO',  dir: -1, mode: 'ABS', val: 3  },
    { word: 'KILO',  dir:  1, mode: 'ABS', val: 21 },
    { word: 'LIMA',  dir: -1, mode: 'ABS', val: 9  },
    { word: 'OSCAR', dir:  1, mode: 'ABS', val: 15 },
    { word: 'TANGO', dir: -1, mode: 'ABS', val: 0  },
  ];

  const SAFE_WORDS_HOMOPHONE = [
    // Cluster 1: TWO / TOO / TO / DO
    { word: 'TWO',    dir:  1, mode: 'ABS',   val: 12 },
    { word: 'TOO',    dir:  1, mode: 'DELTA', val: 10 },
    { word: 'TO',     dir: -1, mode: 'DELTA', val: 6  },
    { word: 'DO',     dir: -1, mode: 'ABS',   val: 6  },
    // Cluster 2: FOUR / FOR / FORE / FLOOR
    { word: 'FOUR',   dir:  1, mode: 'ABS',   val: 4  },
    { word: 'FOR',    dir: -1, mode: 'DELTA', val: 9  },
    { word: 'FORE',   dir:  1, mode: 'DELTA', val: 7  },
    { word: 'FLOOR',  dir: -1, mode: 'ABS',   val: 18 },
    // Cluster 3: RIGHT / WRITE / RED / READ
    { word: 'RIGHT',  dir:  1, mode: 'DELTA', val: 8  },
    { word: 'WRITE',  dir: -1, mode: 'ABS',   val: 15 },
    { word: 'RED',    dir:  1, mode: 'ABS',   val: 9  },
    { word: 'READ',   dir: -1, mode: 'DELTA', val: 5  },
    // Cluster 4: WAIT / WEIGHT / EIGHT / ATE
    { word: 'WAIT',   dir: -1, mode: 'ABS',   val: 21 },
    { word: 'WEIGHT', dir:  1, mode: 'DELTA', val: 11 },
    { word: 'EIGHT',  dir:  1, mode: 'ABS',   val: 8  },
    { word: 'ATE',    dir: -1, mode: 'DELTA', val: 12 },
  ];

  // Stage 4: 9 Words for the CoreS3 3x3 Morse Grid (short 3-letter words + short 3-4 symbol replies!)
  const MORSE_GRID_WORDS = [
    { word: 'BOX', reply: 'AT', pattern: '.- -'   }, // .-- (3 symbols)
    { word: 'SKY', reply: 'IN', pattern: '.. -.'  }, // ..-. (4 symbols)
    { word: 'ARM', reply: 'ME', pattern: '-- .'   }, // --. (3 symbols)
    { word: 'KEY', reply: 'NO', pattern: '-. ---' }, // -.--- (5 symbols)
    { word: 'PIN', reply: 'UP', pattern: '..- .--.' },
    { word: 'RED', reply: 'ON', pattern: '--- -.' }, // ----. (5 symbols)
    { word: 'HOT', reply: 'IT', pattern: '.. -'   }, // ..- (3 symbols)
    { word: 'RUN', reply: 'GO', pattern: '--. ---'},
    { word: 'SET', reply: 'HI', pattern: '.... ..'},
  ];

  // 4 RGB Beacon Colors -> Grid Shift Vector (dRow, dCol)
  const MORSE_COLORS = [
    { id: 0, name: 'AMBER', rgb: [255, 165, 25],  dRow: -1, dCol:  0, dirLabel: 'UP'    },
    { id: 1, name: 'GREEN', rgb: [40,  230, 95],  dRow:  1, dCol:  0, dirLabel: 'DOWN'  },
    { id: 2, name: 'CYAN',  rgb: [40,  210, 255], dRow:  0, dCol: -1, dirLabel: 'LEFT'  },
    { id: 3, name: 'RED',   rgb: [255, 55,  55],  dRow:  0, dCol:  1, dirLabel: 'RIGHT' },
  ];

  const MORSE_ALPHA = {
    A: '.-',   B: '-...', C: '-.-.', D: '-..',  E: '.',    F: '..-.',
    G: '--.',  H: '....', I: '..',   J: '.---', K: '-.-',  L: '.-..',
    M: '--',   N: '-.',   O: '---',  P: '.--.', Q: '--.-', R: '.-.',
    S: '...',  T: '-',    U: '..-',  V: '...-', W: '.--',  X: '-..-',
    Y: '-.--', Z: '--..',
  };

  // Stage 5: Stroop Override Colors (distinct high-contrast CRT palette)
  const STROOP_COLORS = [
    { id: 0, name: 'RED',    hex: '#ef4444' },
    { id: 1, name: 'BLUE',   hex: '#38bdf8' },
    { id: 2, name: 'GREEN',  hex: '#4ade80' },
    { id: 3, name: 'YELLOW', hex: '#fde047' },
  ];

  const FeatureFlag = Object.freeze({
    SER: 1 << 0,
    PAR: 1 << 1,
    USB: 1 << 2,
    NET: 1 << 3,
  });

  const JUMPER_COLORS = ['#f97316', '#38bdf8', '#facc15', '#a855f7'];

  BombSim.TICK_MS = TICK_MS;
  BombSim.DifficultyId = DifficultyId;
  BombSim.DIFFICULTY_PROFILES = DIFFICULTY_PROFILES;
  BombSim.GAME_CONFIG = GAME_CONFIG;
  BombSim.CAD_LAYOUT = CAD_LAYOUT;
  BombSim.GamePhase = GamePhase;
  BombSim.StageId = StageId;
  BombSim.HapticEffect = HapticEffect;
  BombSim.SoundEffect = SoundEffect;
  BombSim.PATCH_READINGS = PATCH_READINGS;
  BombSim.SIMON_GLYPHS = SIMON_GLYPHS;
  BombSim.NATO_PHRASES = NATO_PHRASES;
  BombSim.NATO_WORD_NAMES = NATO_WORD_NAMES;
  BombSim.SAFE_WORDS_TUTORIAL = SAFE_WORDS_TUTORIAL;
  BombSim.SAFE_WORDS_HOMOPHONE = SAFE_WORDS_HOMOPHONE;
  BombSim.MORSE_GRID_WORDS = MORSE_GRID_WORDS;
  BombSim.MORSE_COLORS = MORSE_COLORS;
  BombSim.MORSE_ALPHA = MORSE_ALPHA;
  BombSim.LABYRINTH = LABYRINTH;
  BombSim.SLIDERS = SLIDERS;
  BombSim.STROOP_COLORS = STROOP_COLORS;
  BombSim.FeatureFlag = FeatureFlag;
  BombSim.JUMPER_COLORS = JUMPER_COLORS;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
