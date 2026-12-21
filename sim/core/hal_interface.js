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
      lidClosed: true,
      ambientLightLux: 0,
      micLevel: 0.0,

      // IMU (CoreS3 BMI270)
      tiltDeg: 0.0,
      angularRateDegS: 0.0,
      // 2-axis whole-box tilt (Stage 4 Labyrinth ball physics; hardware -> BMI270 pitch/roll)
      tiltPitchDeg: 0.0,   // + = board tilts away from player (ball rolls down-screen)
      tiltRollDeg: 0.0,    // + = ball rolls right

      // 3x Simon LED Buttons
      simonBtnDown: [false, false, false],
      simonBtnPressed: [false, false, false],

      // Rotary Encoder
      encoderDelta: 0,

      // FH206 2x6 Patchboard continuity bridges (starts EMPTY!)
      patchBridges: [],
      patchAdded: null,
      patchRemoved: null,

      // Morse TX Mechanical Switch
      morseBtnDown: false,
      morseQuickTap: false, // Latched if pressed+released within a single 20 ms tick!

      // 12-Key Capacitive Touch Keypad
      keypadKeyPressed: null,

      // CoreS3 320x240 Capacitive Touch Screen (FT6336)
      // x/y in screen pixels 0..319 / 0..239; tapped is a down-edge latch for one tick.
      coreTouch: { pressed: false, x: 0, y: 0, tapped: false },
    };
  }

  function createOutputState() {
    return {
      clockText: '0500',
      clockColon: true,
      clockBlink: false,

      // Daisy-chained 15-LED RGB strip on Port B G8:
      //   [0..4]  = 5-LED Strike Hazard Bar
      //   [5..14] = 10-LED Nitroglycerine Agitation Guard
      stripRgb: Array.from({ length: 15 }, () => [0, 0, 0]),

      simonLed: [0, 0, 0],
      ringLed: new Array(24).fill(0),
      morseLedRgb: [0, 0, 0],
      morseBtnLedRgb: [0, 0, 0],

      bottomOled: {
        modelLot: '',
        features: [],
        barcodeBits: 0,
        visible: false,
      },

      // Diegetic CoreS3 320x240 CRT Display Telemetry
      coreDisplay: {
        phase: 0,
        stage: 0,
        difficulty: 1,
        transitionMs: 0,
        faultFlashMs: 0,
        faultText: '',
        elapsedMs: 0,
        strikes: 0,

        // Stage 1 (Patchbay: Live Multimeter Probing)
        patchProbed: false,
        patchReadingId: -1,
        patchReadingCode: 'AWAITING PROBE',
        patchProbePulled: false,

        // Stage 2 (Simon: Steady Schematic Glyph + Phase Relay)
        simonGlyphId: 0,
        simonPhaseInverted: false,
        simonRound: 1,
        simonMaxRound: 4,

        // Stage 3 (Safe: Bold Word Prompt — NO POS HUD!)
        safeWord: '',
        safeStep: 0,
        safeTotalSteps: 3,
        safeHoldProgress: 0,

        // Stage 4 (Morse: 3x3 Word Grid — NO live TX letter spoiler!)
        morseGrid: [],          // 9 entries { word, reply, pattern }
        morseShowRawDots: false,
        morseShowReplyCode: true,
        morseBeaconOn: false,
        morseBeaconColorRgb: [255, 165, 25],
        morseTxDown: false,
        morseTxIsDash: false,
        morseTxTapCount: 0,

        // Stage 5 (Keypad: Stroop Override Test)
        stroopWord: 'RED',
        stroopInkId: 1,
        stroopBoxes: [
          { key: '1', colorId: 0 },
          { key: '2', colorId: 1 },
          { key: '3', colorId: 2 },
          { key: '4', colorId: 3 },
        ],
        stroopRound: 0,
        stroopTotalRounds: 4,

        // Optional Shortwave Numbers Station Tuner
        voiceTunedChan: 0,
        voiceSignal: 0.0,
        voiceLocked: false,
        voiceSpeaking: false,
        voiceEntered: '',

        // Stage 4 (Labyrinth: ball physics + drop animation)
        labBallX: 18,
        labBallY: 118,
        labDropHoleIdx: -1,     // -1 = free rolling; 0..8 = sinking into hole
        labDropMs: 0,           // 0..DROP_ANIM_MS progress while sinking
        labResetFlashMs: 0,     // Red flash after a wrong-hole strike

        // Stage 6 (Sliders: live track state rendered by cores3_canvas)
        sliderTracks: [],       // [{ posNorm: 0..1, dirUp, locked, targetZone (1..5), flashMs }]
      },

      hapticCue: 0,
      soundCue: 0,
      radioActive: false,
      radioSignal: 0.0,
      radioDist: 12,
      radioDialMoved: false,
      voiceSpeakChar: '',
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
    inp.morseQuickTap = false;
    inp.keypadKeyPressed = null;
    inp.coreTouch.tapped = false;
  }

  function clearTickCues(out) {
    out.hapticCue = 0;
    out.soundCue = 0;
    out.radioActive = false;
    out.radioDialMoved = false;
    out.voiceSpeakChar = '';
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
