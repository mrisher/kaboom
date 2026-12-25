// ============================================================================
// sim/core/game_engine.js — Master Sequential 5-Stage Bomb Engine
// Configurable via DIFFICULTY_PROFILES (TUTORIAL / NORMAL / HARD).
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function formatClock(ms) {
    const clamped = Math.max(0, Math.ceil(ms / 1000));
    const mins = Math.floor(clamped / 60);
    const secs = clamped % 60;
    return String(mins).padStart(2, '0') + String(secs).padStart(2, '0');
  }

  function createGameEngine(initialSeed, initialDifficulty) {
    const cfg = BombSim.GAME_CONFIG;
    const Phase = BombSim.GamePhase;
    const Stage = BombSim.StageId;
    const defaultSeed = (initialSeed >>> 0) || 0x424f4d42;
    const defaultDiff = (initialDifficulty !== undefined) ? initialDifficulty : BombSim.DifficultyId.NORMAL;

    const engine = {
      phase: Phase.ARMED_CLOSED,
      stage: Stage.PATCH,
      difficultyId: defaultDiff,
      config: null,
      remainingMs: 300000,
      strikes: 0,
      transitionMs: 0,
      faultFlashMs: 0,
      lastWholeSecond: -1,
      elapsedMs: 0,
      wasLidClosed: true,

      imu: null,
      patch: null,
      simon: null,
      safe: null,
      lab: null,
      morse: null,
      sliders: null,
      keypad: null,
      voicePin: null,
      voiceOverride: null, // null = use difficulty default; true/false = UI toggle

      setVoicePinOverride(val) {
        this.voiceOverride = val;
        if (this.config && this.config.voicePin) {
          this.config.voicePin.enabled = (val === null)
            ? !!this.config.difficulty.voicePinEnabled
            : !!val;
        }
      },

      reset(newSeed, newDifficulty) {
        if (newDifficulty !== undefined) this.difficultyId = newDifficulty;
        const s = (newSeed !== undefined ? (newSeed >>> 0) : ((this.config ? this.config.seed + 1 : defaultSeed) >>> 0)) || 1;
        this.config = BombSim.generateBombConfig(s, this.difficultyId);
        if (this.voiceOverride !== null) {
          this.config.voicePin.enabled = !!this.voiceOverride;
        }
        const diff = this.config.difficulty;

        this.phase = Phase.ARMED_CLOSED;
        this.stage = Stage.PATCH;
        this.remainingMs = diff.initialTimeMs;
        this.strikes = 0;
        this.transitionMs = 0;
        this.faultFlashMs = 0;
        this.lastWholeSecond = Math.ceil(this.remainingMs / 1000);
        this.elapsedMs = 0;
        this.wasLidClosed = true;

        this.imu      = BombSim.createImuGuardState();
        this.patch    = BombSim.createPatchState(this.config);
        this.simon    = BombSim.createSimonState(this.config);
        this.safe     = BombSim.createSafeState(this.config);
        this.lab      = BombSim.createLabyrinthState(this.config);
        this.morse    = BombSim.createMorseState(this.config);
        this.sliders  = BombSim.createSliderState(this.config);
        this.keypad   = BombSim.createKeypadState(this.config);
        this.voicePin = BombSim.createVoicePinState(this.config);
      },

      // Dev / GM helper: skip straight to any stage (0..5) for playtesting
      jumpToStage(targetStage) {
        if (this.phase === Phase.ARMED_CLOSED || this.phase === Phase.BOOT_FAULT) this.phase = Phase.RUNNING;
        this.stage = Math.max(Stage.PATCH, Math.min(Stage.VOICE_PIN, targetStage));
        this.patch.solved  = this.stage > Stage.PATCH;
        this.simon.solved  = this.stage > Stage.SIMON;
        this.safe.solved   = this.stage > Stage.SAFE;
        this.lab.solved    = this.stage > Stage.LABYRINTH;
        this.morse.solved  = this.stage > Stage.MORSE;
        this.morse.rawBuffer = '';
        this.morse.wasDown = false;
        this.morse.pressMs = 0;
        this.morse.releaseMs = 0;
        this.sliders.solved = this.stage > Stage.SLIDERS;
        this.keypad.solved = this.stage > Stage.KEYPAD;
        this.keypad.roundIdx = 0;
        this.voicePin = BombSim.createVoicePinState(this.config);
        this.transitionMs = 220;
      },

      tick(inp, out, dtMs) {
        const Haptic = BombSim.HapticEffect;
        const Sfx = BombSim.SoundEffect;
        const diff = this.config.difficulty;

        BombSim.clearTickCues(out);
        this.elapsedMs += dtMs;

        out.bottomOled.modelLot = this.config.modelLot;
        out.bottomOled.features = this.config.features;
        out.bottomOled.barcodeBits = this.config.barcodeBits;

        out.coreDisplay.elapsedMs = this.elapsedMs;
        out.coreDisplay.phase = this.phase;
        out.coreDisplay.stage = this.stage;
        out.coreDisplay.difficulty = diff.id;
        out.coreDisplay.strikes = this.strikes;

        // Lid Reed Switch Trigger (closing lid resets & advances seed!)
        if (inp.lidClosed && !this.wasLidClosed) {
          this.reset((this.config.seed + 0x9e3779b9) >>> 0, this.difficultyId);
          out.eventLog.push(`LID CLOSED -> Reset [${diff.name}] (seed 0x${this.config.seed.toString(16).toUpperCase()})`);
        }

        // --- ARMED_CLOSED ---
        if (this.phase === Phase.ARMED_CLOSED) {
          if (!inp.lidClosed) {
            if (inp.patchBridges.length > 0) {
              this.phase = Phase.BOOT_FAULT;
              out.soundCue = Sfx.STRIKE;
              out.hapticCue = Haptic.WARNING;
              out.eventLog.push('FAULT: Remove patchbay wires before arming!');
            } else {
              this.phase = Phase.RUNNING;
              this.transitionMs = 280;
              out.soundCue = Sfx.ARM_OPEN;
              out.hapticCue = Haptic.RELAY_CLACK;
              out.eventLog.push(`LID OPENED -> Armed [${diff.name}] (${this.config.modelLot})`);
            }
          } else {
            out.clockText = '----';
            out.clockColon = false;
            out.clockBlink = false;
            for (let i = 0; i < 15; i++) out.stripRgb[i] = [0, 0, 0];
            out.simonLed = [0, 0, 0];
            out.ringLed.fill(0);
            out.morseLedRgb = [0, 0, 0];
            out.morseBtnLedRgb = [0, 0, 0];
            out.bottomOled.visible = false;
            out.coreDisplay.phase = Phase.ARMED_CLOSED;
            this.wasLidClosed = inp.lidClosed;
            return;
          }
        }

        this.wasLidClosed = inp.lidClosed;

        // --- BOOT_FAULT (Jumpers present on TX/RX at boot) ---
        if (this.phase === Phase.BOOT_FAULT) {
          if (inp.patchBridges.length === 0) {
            this.phase = Phase.RUNNING;
            this.transitionMs = 280;
            out.coreDisplay.phase = Phase.RUNNING;
            out.soundCue = Sfx.ARM_OPEN;
            out.hapticCue = Haptic.RELAY_CLACK;
            out.eventLog.push(`PATCHBAY CLEARED -> Armed [${diff.name}] (${this.config.modelLot})`);
          } else {
            const flash = Math.floor(this.elapsedMs / 350) % 2 === 0;
            out.clockText = '----';
            out.clockColon = false;
            out.clockBlink = true;
            for (let i = 0; i < 5; i++) out.stripRgb[i] = flash ? [255, 110, 15] : [60, 10, 5];
            for (let i = 5; i < 15; i++) out.stripRgb[i] = [0, 0, 0];
            out.simonLed = [0, 0, 0];
            out.ringLed.fill(0);
            out.morseLedRgb = [0, 0, 0];
            out.morseBtnLedRgb = [0, 0, 0];
            out.bottomOled.visible = false;
            out.coreDisplay.phase = Phase.BOOT_FAULT;
            return;
          }
        }

        // --- DEFUSED / EXPLODED ---
        if (this.phase === Phase.DEFUSED || this.phase === Phase.EXPLODED) {
          out.clockColon = true;
          out.clockBlink = (this.phase === Phase.EXPLODED);
          out.bottomOled.visible = true;
          out.coreDisplay.phase = this.phase;
          if (this.phase === Phase.DEFUSED) {
            for (let i = 0; i < 15; i++) out.stripRgb[i] = [20, 200, 80];
            out.ringLed.fill(0.5);
            out.morseLedRgb = [20, 200, 80];
          } else {
            const flash = Math.floor(this.elapsedMs / 220) % 2 === 0;
            for (let i = 0; i < 15; i++) out.stripRgb[i] = flash ? [255, 25, 25] : [30, 0, 0];
            out.ringLed.fill(flash ? 1.0 : 0.0);
            out.morseLedRgb = flash ? [255, 25, 25] : [0, 0, 0];
          }
          return;
        }

        // --- RUNNING ---
        if (this.transitionMs > 0) this.transitionMs = Math.max(0, this.transitionMs - dtMs);
        if (this.faultFlashMs > 0) this.faultFlashMs = Math.max(0, this.faultFlashMs - dtMs);
        out.coreDisplay.transitionMs = this.transitionMs;
        out.coreDisplay.faultFlashMs = this.faultFlashMs;

        const timeMult = 1.0 + this.strikes * diff.strikeTimeMult;
        this.remainingMs = Math.max(0, this.remainingMs - dtMs * timeMult);
        out.clockText = formatClock(this.remainingMs);
        out.clockColon = (Math.floor(this.remainingMs / 500) % 2) === 0;
        out.clockBlink = this.remainingMs < 30000;

        const wholeSec = Math.ceil(this.remainingMs / 1000);
        if (wholeSec !== this.lastWholeSecond) {
          this.lastWholeSecond = wholeSec;
          if (out.soundCue === Sfx.NONE) out.soundCue = Sfx.TICK;
          if (this.remainingMs < 30000 && out.hapticCue === Haptic.NONE) {
            out.hapticCue = Haptic.HEARTBEAT;
          }
        }

        // 1. Always-On Nitroglycerine Guard (Pixels 5..14)
        let anyStrike = false;
        let stageSolved = false;
        let softRelay = false;

        if (BombSim.updateImuGuard(this.imu, inp, out, diff, dtMs)) {
          anyStrike = true;
          out.coreDisplay.faultText = 'NITRO AGITATION';
        }
        out.bottomOled.visible = this.imu.oledReadable;

        // 2. Active Sequential Stage Update
        const inTrans = this.transitionMs > 0;
        const rPatch     = BombSim.updatePatchPuzzle(this.patch, inp, out, !inTrans && this.stage === Stage.PATCH);
        const rSimon     = BombSim.updateSimonPuzzle(this.simon, inp, out, this.strikes, diff, dtMs, !inTrans && this.stage === Stage.SIMON);
        const rSafe      = BombSim.updateSafePuzzle(this.safe, inp, out, dtMs, !inTrans && this.stage === Stage.SAFE);
        const rLab       = BombSim.updateLabyrinthPuzzle(this.lab, inp, out, this.config, this.strikes, dtMs, !inTrans && this.stage === Stage.LABYRINTH);
        const rMorse     = BombSim.updateMorsePuzzle(this.morse, inp, out, dtMs, !inTrans && this.stage === Stage.MORSE);
        const rSliders   = BombSim.updateSliderPuzzle(this.sliders, inp, out, this.config, dtMs, !inTrans && this.stage === Stage.SLIDERS);
        const rKeypad    = BombSim.updateKeypadPuzzle(this.keypad, inp, out, !inTrans && this.stage === Stage.KEYPAD);
        const rVoice     = BombSim.updateVoicePinPuzzle(this.voicePin, inp, out, dtMs, !inTrans && this.stage === Stage.VOICE_PIN);

        if (rPatch.softRelay || rSimon.softRelay || rSafe.softRelay || rLab.softRelay || rSliders.softRelay || rKeypad.softRelay || rVoice.softRelay) softRelay = true;
        if (rPatch.strike || rSimon.strike || rSafe.strike || rLab.strike || rMorse.strike || rSliders.strike || rKeypad.strike || rVoice.strike) anyStrike = true;
        if (rPatch.solvedNow || rSimon.solvedNow || rSafe.solvedNow || rLab.solvedNow || rMorse.solvedNow || rSliders.solvedNow || rKeypad.solvedNow || rVoice.solvedNow) stageSolved = true;

        // 3. Dispatch Strike / Stage Transition
        if (anyStrike) {
          this.strikes++;
          this.faultFlashMs = 750;
          out.coreDisplay.strikes = this.strikes;
          out.coreDisplay.faultFlashMs = this.faultFlashMs;
          out.hapticCue = Haptic.STRIKE;
          out.soundCue = Sfx.STRIKE;
        } else if (stageSolved) {
          const finalStage = this.config.voicePin.enabled ? Stage.VOICE_PIN : Stage.KEYPAD;
          if (this.stage < finalStage) {
            this.stage++;
            this.transitionMs = cfg.STAGE_TRANSITION_MS;
            out.coreDisplay.stage = this.stage;
            out.coreDisplay.transitionMs = this.transitionMs;
            out.hapticCue = Haptic.RELAY_CLACK;
            out.soundCue = Sfx.RELAY_STAGE;
          } else {
            this.phase = Phase.DEFUSED;
            out.coreDisplay.phase = Phase.DEFUSED;
            out.hapticCue = Haptic.RELAY_CLACK;
            out.soundCue = Sfx.DEFUSED;
            out.eventLog.push(`*** DEVICE SAFE — DISARMED AT ${out.clockText.slice(0,2)}:${out.clockText.slice(2)} ***`);
          }
        } else if (softRelay) {
          out.hapticCue = Haptic.BUTTON_TAP;
          out.soundCue = Sfx.RELAY_SOFT;
        }

        // 4. Render Pixels 0..4 (5-LED Escalating Hazard Strike Bar!)
        // On HARD (maxStrikes=3), LEDs 3 & 4 show dim red "locked out" ceiling
        const strikeColors = [
          [245, 190, 20],
          [250, 140, 15],
          [255,  90, 15],
          [255,  45, 25],
          [255,  15, 15],
        ];
        for (let i = 0; i < 5; i++) {
          if (i >= diff.maxStrikes) {
            out.stripRgb[i] = [32, 4, 4]; // Inactive ceiling on HARD (3-strike cap)
          } else if (i < this.strikes) {
            const blink = (i === this.strikes - 1 && this.faultFlashMs > 0 && Math.floor(this.elapsedMs / 90) % 2 === 0);
            out.stripRgb[i] = blink ? [255, 255, 255] : strikeColors[i];
          } else {
            out.stripRgb[i] = [12, 10, 10];
          }
        }

        // 5. Detonation Check
        if (this.phase === Phase.RUNNING && (this.strikes >= diff.maxStrikes || this.remainingMs <= 0)) {
          this.phase = Phase.EXPLODED;
          out.coreDisplay.phase = Phase.EXPLODED;
          out.soundCue = Sfx.EXPLODED;
          out.hapticCue = Haptic.STRIKE;
          out.eventLog.push(
            this.strikes >= diff.maxStrikes
              ? `*** DETONATED (${diff.maxStrikes} STRIKES) ***`
              : '*** DETONATED (TIMER EXPIRED) ***'
          );
        }
      },
    };

    engine.reset(defaultSeed, defaultDiff);
    return engine;
  }

  BombSim.formatClock = formatClock;
  BombSim.createGameEngine = createGameEngine;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
