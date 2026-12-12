// ============================================================================
// sim/core/hal_interface.js — Mirrors future firmware/include/bomb_hal.h
// Defines plain fixed-shape InputState and OutputState structs exchanged
// between the pure core engine and either BrowserHAL or CoreS3HAL.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createInputState() {
    return {
      // Lid & Environment
      lidClosed: true,          // Grove Magnetic Reed Switch (Port B G9) + LTR-553
      ambientLightLux: 0,       // CoreS3 LTR-553 ambient light sensor
      micLevel: 0.0,            // CoreS3 ES7210 dual MEMS mics (0.0..1.0)

      // IMU (CoreS3 BMI270)
      tiltDeg: 0.0,             // Physical flip/tilt angle (0..180 deg)
      angularRateDegS: 0.0,     // Instantaneous gyro magnitude (deg/s)

      // 3x Simon LED Buttons (EXT.IO2 0x46 IO0..2)
      simonBtnDown: [false, false, false],
      simonBtnPressed: [false, false, false],

      // Rotary Encoder (EXT.IO2 0x45 IO0..1)
      encoderDelta: 0,          // Detents turned since last tick (+CW, -CCW)

      // FH206 2x6 Patchboard continuity bridges (starts EMPTY!)
      // Each entry: { fromPin, toPin } where 0..5 = 0xA1..0xA6, 6..11 = 0xB1..0xB6
      patchBridges: [],
      patchAdded: null,         // { fromPin, toPin } if a bridge was just inserted this tick
      patchRemoved: null,       // { fromPin, toPin } if a bridge was just removed this tick

      // Morse TX Mechanical Switch (EXT.IO2 0x46 IO3)
      morseBtnDown: false,

      // 12-Key Capacitive Touch Keypad (Port C UART)
      keypadKeyPressed: null,   // '0'..'9', '*', '#', or null
    };
  }

  function createOutputState() {
    return {
      // 4-Digit 7-Segment Countdown Clock (104030003)
      clockText: '0500',
      clockColon: true,
      clockBlink: false,

      // Daisy-chained 15-LED RGB strip on Port B G8:
      //   [0..4]  = 5-LED Kitronik ZIP Stick (5-Strike Hazard Bar)
      //   [5..14] = 10-LED Grove Stick (Nitroglycerine Agitation Guard)
      stripRgb: Array.from({ length: 15 }, () => [0, 0, 0]),

      // 3x Simon Button LEDs (EXT.IO2 0x46 IO4..6)
      simonLed: [0, 0, 0],

      // 24-LED Circular Ring (104030013, 24 white LEDs)
      ringLed: new Array(24).fill(0),

      // Morse 8mm RGB Beacon (104020048) & TX Switch RGB Echo (111020049)
      morseLedRgb: [0, 0, 0],
      morseBtnLedRgb: [0, 0, 0],

      // Bottom-corner 0.96" Yellow/Blue OLED (104020249, 0x3C)
      bottomOled: {
        modelLot: '',           // e.g. "MK4-68"
        features: [],           // [{ name: 'SER', on: true }, ...]
        barcodeBits: 0,
        visible: false,
      },

      // Diegetic CoreS3 320x240 CRT Screen Telemetry (no HUD win text!)
      coreDisplay: {
        phase: 0,
        stage: 0,
        transitionMs: 0,        // >0 renders brief CRT static re-sync glitch
        faultFlashMs: 0,        // >0 flashes CRT amber/red fault line
        faultText: '',
        elapsedMs: 0,
        strikes: 0,

        // Stage 1 (Patch) oscilloscope telemetry
        busVoltage: 24,         // 24 or 48
        shuntEngaged: false,
        bypassEngaged: false,
        patchStepCount: 2,
        patchStepDone: 0,

        // Stage 2 (Simon) cryptic glyph
        simonGlyphId: 0,
        simonFlashingColor: -1,

        // Stage 3 (Safe) seismic tumbler proximity (0..1)
        safePos: 0,
        safeProximity: 0,       // Higher when close to hidden target detent
        safeHoldProgress: 0,    // 0..1 while locking tumbler
        safeTumblersLocked: 0,

        // Stage 4 (Morse) RF carrier & live TX waveform
        morseFreq: '3.505',
        morseBeaconOn: false,
        morseTxDown: false,
        morseBuffer: '',

        // Stage 5 (Keypad) override terminal
        keypadEntry: '',
      },

      // One-shot cues emitted during this tick
      hapticCue: 0,
      soundCue: 0,
      eventLog: [],
    };
  }

  function clearEdgeInputs(inp) {
    inp.simonBtnPressed[0] = false;
    inp.simonBtnPressed[1] = false;
    inp.simonBtnPressed[2] = false;
    inp.encoderDelta = 0;
    inp.patchAdded = null;
    inp.patchRemoved = null;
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
