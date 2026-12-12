// ============================================================================
// sim/core/game_engine.js — Master Sequential 5-Stage Bomb State Machine
// Stage Flow: PATCH -> SIMON -> SAFE -> MORSE -> KEYPAD (with CRT transitions)
// Background Always-On: 5-LED Strike Hazard Bar + 10-LED Nitroglycerine Guard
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

  function createGameEngine(initialSeed) {
    const cfg = BombSim.GAME_CONFIG;
    const Phase = BombSim.GamePhase;
    const Stage = BombSim.StageId;
    const seed = (initialSeed >>> 0) || 0x424f4d42;

    const engine = {
      phase: Phase.ARMED_CLOSED,
      stage: Stage.PATCH,
      config: null,
      remainingMs: cfg.INITIAL_TIME_MS,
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
      morse: null,
      keypad: null,

      reset(newSeed) {
        const s = (newSeed !== undefined ? (newSeed >>> 0) : ((this.config ? this.config.seed + 1 : seed) >>> 0)) || 1;
        this.config = BombSim.generateBombConfig(s);
        this.phase = Phase.ARMED_CLOSED;
        this.stage = Stage.PATCH;
        this.remainingMs = cfg.INITIAL_TIME_MS;
        this.strikes = 0;
        this.transitionMs = 0;
        this.faultFlashMs = 0;
        this.lastWholeSecond = Math.ceil(this.remainingMs / 1000);
        this.elapsedMs = 0;
        this.wasLidClosed = true;

        this.imu    = BombSim.createImuGuardState();
        this.patch  = BombSim.createPatchState(this.config);
        this.simon  = BombSim.createSimonState(this.config);
        this.safe   = BombSim.createSafeState(this.config);
        this.morse  = BombSim.createMorseState(this.config);
        this.keypad = BombSim.createKeypadState(this.config);
      },

      tick(inp, out, dtMs) {
        const Haptic = BombSim.HapticEffect;
        const Sfx = BombSim.SoundEffect;

        BombSim.clearTickCues(out);
        this.elapsedMs += dtMs;

        // Bottom-corner OLED hardware plate
        out.bottomOled.modelLot = this.config.modelLot;
        out.bottomOled.features = this.config.features;
        out.bottomOled.barcodeBits = this.config.barcodeBits;

        // CoreS3 display base telemetry
        out.coreDisplay.elapsedMs = this.elapsedMs;
        out.coreDisplay.phase = this.phase;
        out.coreDisplay.stage = this.stage;
        out.coreDisplay.strikes = this.strikes;
        out.coreDisplay.busVoltage = this.config.busVoltage;

        // --- Lid Reed Switch Trigger (Closing lid resets/re-arms!) ---
        if (inp.lidClosed && !this.wasLidClosed) {
          this.reset((this.config.seed + 0x9e3779b9) >>> 0);
          out.eventLog.push(`LID CLOSED -> Reset & re-armed (seed 0x${this.config.seed.toString(16).toUpperCase()})`);
        }

        // --- Phase: ARMED_CLOSED ---
        if (this.phase === Phase.ARMED_CLOSED) {
          if (!inp.lidClosed) {
            this.phase = Phase.RUNNING;
            this.transitionMs = 300;
            out.soundCue = Sfx.ARM_OPEN;
            out.hapticCue = Haptic.RELAY_CLACK;
            out.eventLog.push(`LID OPENED -> Armed (${this.config.modelLot}, BUS ${this.config.busVoltage}V)`);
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

        // --- Phase: DEFUSED or EXPLODED ---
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

        // --- Phase: RUNNING ---
        if (this.transitionMs > 0) this.transitionMs = Math.max(0, this.transitionMs - dtMs);
        if (this.faultFlashMs > 0) this.faultFlashMs = Math.max(0, this.faultFlashMs - dtMs);
        out.coreDisplay.transitionMs = this.transitionMs;
        out.coreDisplay.faultFlashMs = this.faultFlashMs;

        // Slight countdown acceleration with strikes (1.0x up to 1.6x)
        const timeMult = 1.0 + this.strikes * 0.15;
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

        // 1. Always-On Nitroglycerine Guard (Pixels 5..14 = 10-LED stick)
        let anyStrike = false;
        let stageSolved = false;
        let softRelay = false;

        if (BombSim.updateImuGuard(this.imu, inp, out, dtMs)) {
          anyStrike = true;
          out.coreDisplay.faultText = 'NITRO AGITATION';
        }
        out.bottomOled.visible = this.imu.oledReadable;

        // 2. Sequential Active Stage Update (only current stage accepts input & wakes hardware)
        const inTransition = this.transitionMs > 0;
        const rPatch  = BombSim.updatePatchPuzzle(this.patch, inp, out, !inTransition && this.stage === Stage.PATCH);
        const rSimon  = BombSim.updateSimonPuzzle(this.simon, inp, out, this.strikes, dtMs, !inTransition && this.stage === Stage.SIMON);
        const rSafe   = BombSim.updateSafePuzzle(this.safe, inp, out, dtMs, !inTransition && this.stage === Stage.SAFE);
        const rMorse  = BombSim.updateMorsePuzzle(this.morse, inp, out, dtMs, !inTransition && this.stage === Stage.MORSE);
        const rKeypad = BombSim.updateKeypadPuzzle(this.keypad, inp, out, !inTransition && this.stage === Stage.KEYPAD);

        if (rPatch.softRelay) softRelay = true;
        if (rPatch.strike || rSimon.strike || rSafe.strike || rMorse.strike || rKeypad.strike) anyStrike = true;
        if (rPatch.solvedNow || rSimon.solvedNow || rSafe.solvedNow || rMorse.solvedNow || rKeypad.solvedNow) stageSolved = true;

        // 3. Dispatch Strike or Diegetic Stage Transition (Relay Clack + CRT Glitch)
        if (anyStrike) {
          this.strikes++;
          this.faultFlashMs = 750;
          out.coreDisplay.strikes = this.strikes;
          out.coreDisplay.faultFlashMs = this.faultFlashMs;
          out.hapticCue = Haptic.STRIKE;
          out.soundCue = Sfx.STRIKE;
        } else if (stageSolved) {
          if (this.stage < Stage.KEYPAD) {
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
        //    Escalating colors: Amber -> Orange -> Orange-Red -> Red -> Critical Red
        const strikeColors = [
          [245, 190, 20], // Strike 1
          [250, 140, 15], // Strike 2
          [255,  90, 15], // Strike 3
          [255,  45, 25], // Strike 4
          [255,  15, 15], // Strike 5 (Detonate)
        ];
        for (let i = 0; i < 5; i++) {
          if (i < this.strikes) {
            // Pulse newest strike LED during fault flash
            const blink = (i === this.strikes - 1 && this.faultFlashMs > 0 && Math.floor(this.elapsedMs / 90) % 2 === 0);
            out.stripRgb[i] = blink ? [255, 255, 255] : strikeColors[i];
          } else {
            out.stripRgb[i] = [12, 10, 10];
          }
        }

        // 5. Detonation check (5 strikes or timer = 0)
        if (this.phase === Phase.RUNNING && (this.strikes >= cfg.MAX_STRIKES || this.remainingMs <= 0)) {
          this.phase = Phase.EXPLODED;
          out.coreDisplay.phase = Phase.EXPLODED;
          out.soundCue = Sfx.EXPLODED;
          out.hapticCue = Haptic.STRIKE;
          out.eventLog.push(
            this.strikes >= cfg.MAX_STRIKES ? '*** DETONATED (5 STRIKES) ***' : '*** DETONATED (TIMER EXPIRED) ***'
          );
        }
      },
    };

    engine.reset(seed);
    return engine;
  }

  BombSim.formatClock = formatClock;
  BombSim.createGameEngine = createGameEngine;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
