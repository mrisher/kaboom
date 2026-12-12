// ============================================================================
// sim/core/hal_interface.js — Mirrors future firmware/include/bomb_hal.h
// Defines plain fixed-shape InputState and OutputState structs exchanged
// between the pure core engine and either BrowserHAL or CoreS3HAL.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Mirrors C++ struct BombInputs (sampled every 20 ms tick by HAL)
   */
  function createInputState() {
    return {
      // Lid & Environment
      lidClosed: true,          // Grove Magnetic Reed Switch (Port B G9) + LTR-553
      ambientLightLux: 0,       // CoreS3 LTR-553 ambient light sensor
      micLevel: 0.0,            // CoreS3 ES7210 dual MEMS mics (0.0..1.0)

      // IMU (CoreS3 BMI270)
      tiltDeg: 0.0,             // Physical tilt angle (-90..+90 deg)
      angularRateDegS: 0.0,     // Instantaneous angular speed (deg/s)

      // 3x Simon LED Buttons (EXT.IO2 0x46 IO0..2)
      simonBtnDown: [false, false, false],
      simonBtnPressed: [false, false, false], // Rising edge this tick

      // Rotary Encoder (EXT.IO2 0x45 IO0..1)
      encoderDelta: 0,          // Detents turned since last tick (+CW, -CCW)

      // FH206 2x6 Patchboard jumpers: array of { colorId, fromPin, toPin }
      // Pin encoding: 0..5 = A1..A6, 6..11 = B1..B6 (-1 = unplugged)
      patchWires: [],
      patchChanged: false,      // True on any tick a wire was pulled or plugged

      // Morse TX Mechanical Switch (EXT.IO2 0x46 IO3)
      morseBtnDown: false,

      // 12-Key Capacitive Touch Keypad (Port C UART) — char or null this tick
      keypadKeyPressed: null,   // '0'..'9', '*', '#', or null
    };
  }

  /**
   * Mirrors C++ struct BombOutputs (written by engine, rendered by HAL)
   */
  function createOutputState() {
    return {
      // 4-Digit 7-Segment Countdown Clock (104030003)
      clockText: '0500',        // 4 chars
      clockColon: true,
      clockBlink: false,

      // Daisy-chained 15-LED RGB strip on Port B G8:
      //   [0..4]  = 5-LED Kitronik ZIP Stick (5 Puzzle Modules status)
      //   [5..14] = 10-LED Grove Stick (Nitroglycerine Agitation / Motion Guard)
      stripRgb: Array.from({ length: 15 }, () => [0, 0, 0]),

      // 3x Simon Button LEDs (EXT.IO2 0x46 IO4..6) — brightness 0..1
      simonLed: [0, 0, 0],

      // 24-LED Circular Ring (104030013, 24 white LEDs, index 0 = 12 o'clock CW)
      ringLed: new Array(24).fill(0),

      // Morse 8mm RGB Beacon (104020048) & TX Switch RGB Echo (111020049)
      morseLedRgb: [0, 0, 0],
      morseBtnLedRgb: [0, 0, 0],

      // Bottom-corner 0.96" OLED (104020249, 0x3C)
      bottomOled: {
        serial: '',
        ports: [],
        barcodeBits: 0,
        visible: false,
      },

      // CoreS3 2.0" IPS Screen state
      coreScreen: {
        phase: 0,
        strikes: 0,
        maxStrikes: 3,
        modulesSolved: [false, false, false, false, false],
        statusLine: 'LID CLOSED',
        subLine: 'OPEN TO ARM',
        keypadEntry: '',
        morseBuffer: '',
      },

      // One-shot cues emitted during this tick (HAL clears after dispatching)
      hapticCue: 0,
      soundCue: 0,
      eventLog: [],             // Human-readable debug events for simulator/serial monitor
    };
  }

  function clearEdgeInputs(inp) {
    inp.simonBtnPressed[0] = false;
    inp.simonBtnPressed[1] = false;
    inp.simonBtnPressed[2] = false;
    inp.encoderDelta = 0;
    inp.patchChanged = false;
    inp.keypadKeyPressed = null;
  }

  function clearTickCues(out) {
    out.hapticCue = 0;
    out.soundCue = 0;
    out.eventLog.length = 0;
  }

  BombSim.createInputState = createInputState;
  BombSim.createOutputState = createOutputState;
  BombSim.clearEdgeInputs = clearEdgeInputs;
  BombSim.clearTickCues = clearTickCues;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
