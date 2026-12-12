// ============================================================================
// sim/core/game_engine.js — Master Fixed-Timestep Bomb State Machine
// Zero DOM dependencies. Mirrors future firmware/src/game_engine.cpp.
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
    const seed = (initialSeed >>> 0) || 0x424f4d42;

    const engine = {
      phase: Phase.ARMED_CLOSED,
      config: null,
      remainingMs: cfg.INITIAL_TIME_MS,
      strikes: 0,
      strikeFlashMs: 0,
      lastWholeSecond: -1,
      elapsedMs: 0,
      wasLidClosed: true,

      // Sub-module states
      imu: null,
      patch: null,
      simon: null,
      safe: null,
      morse: null,
      keypad: null,

      // Reset / re-arm with a new 32-bit seed
      reset(newSeed) {
        const s = (newSeed !== undefined ? (newSeed >>> 0) : ((this.config ? this.config.seed + 1 : seed) >>> 0)) || 1;
        this.config = BombSim.generateBombConfig(s);
        this.phase = Phase.ARMED_CLOSED;
        this.remainingMs = cfg.INITIAL_TIME_MS;
        this.strikes = 0;
        this.strikeFlashMs = 0;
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

      // Fixed-timestep update (dtMs = 20 ms)
      tick(inp, out, dtMs) {
        const Haptic = BombSim.HapticEffect;
        const Sfx = BombSim.SoundEffect;
        const Mod = BombSim.ModuleId;

        BombSim.clearTickCues(out);
        this.elapsedMs += dtMs;

        // Always populate bottom OLED metadata
        out.bottomOled.serial = this.config.serial;
        out.bottomOled.ports = this.config.portLabels;
        out.bottomOled.barcodeBits = this.config.barcodeBits;

        // --- Lid Reed Switch Trigger (Closing lid resets/re-arms!) ---
        if (inp.lidClosed && !this.wasLidClosed) {
          this.reset((this.config.seed + 0x9e3779b9) >>> 0);
          out.eventLog.push(`LID CLOSED -> Reset & re-armed (new seed 0x${this.config.seed.toString(16).toUpperCase()})`);
        }

        // --- Phase: ARMED_CLOSED ---
        if (this.phase === Phase.ARMED_CLOSED) {
          if (!inp.lidClosed) {
            this.phase = Phase.RUNNING;
            out.soundCue = Sfx.ARM_OPEN;
            out.hapticCue = Haptic.MODULE_OK;
            out.eventLog.push(`LID OPENED -> Bomb armed! Serial ${this.config.serial}, ESP-NOW seed synced.`);
          } else {
            out.clockText = '----';
            out.clockColon = false;
            out.clockBlink = false;
            out.stripRgb.forEach((_, i) => (out.stripRgb[i] = [0, 0, 0]));
            out.simonLed = [0, 0, 0];
            out.ringLed.fill(0);
            out.morseLedRgb = [0, 0, 0];
            out.morseBtnLedRgb = [0, 0, 0];
            out.bottomOled.visible = false;
            out.coreScreen.phase = Phase.ARMED_CLOSED;
            out.coreScreen.strikes = 0;
            out.coreScreen.modulesSolved = [false, false, false, false, false];
            out.coreScreen.statusLine = 'STANDBY';
            out.coreScreen.subLine = 'OPEN LID TO ARM';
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
          out.coreScreen.phase = this.phase;
          out.coreScreen.strikes = this.strikes;
          if (this.phase === Phase.DEFUSED) {
            for (let i = 0; i < 15; i++) out.stripRgb[i] = [25, 220, 85];
            out.ringLed.fill(0.7);
            out.morseLedRgb = [25, 220, 85];
            out.coreScreen.statusLine = 'BOMB DEFUSED';
            out.coreScreen.subLine = 'CLOSE LID TO RESET';
          } else {
            const flash = Math.floor(this.elapsedMs / 250) % 2 === 0;
            for (let i = 0; i < 15; i++) out.stripRgb[i] = flash ? [255, 25, 25] : [30, 0, 0];
            out.ringLed.fill(flash ? 1.0 : 0.0);
            out.morseLedRgb = flash ? [255, 25, 25] : [0, 0, 0];
            out.coreScreen.statusLine = 'DETONATED';
            out.coreScreen.subLine = 'CLOSE LID TO RESET';
          }
          return;
        }

        // --- Phase: RUNNING ---
        // Speed up clock slightly with strikes (classic KTaNE tension: 1.0x / 1.25x / 1.5x)
        const timeMult = 1.0 + this.strikes * 0.25;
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

        // Update all hardware puzzle state machines
        let anyStrike = false;
        let anyModuleSolved = false;

        if (BombSim.updateImuGuard(this.imu, inp, out, dtMs)) {
          anyStrike = true;
        }
        out.bottomOled.visible = this.imu.oledReadable;

        const rPatch = BombSim.updatePatchPuzzle(this.patch, inp, out);
        if (rPatch.strike) anyStrike = true;
        if (rPatch.solvedNow) anyModuleSolved = true;

        const rSimon = BombSim.updateSimonPuzzle(this.simon, inp, out, this.strikes, dtMs);
        if (rSimon.strike) anyStrike = true;
        if (rSimon.solvedNow) anyModuleSolved = true;

        const rSafe = BombSim.updateSafePuzzle(this.safe, inp, out, dtMs);
        if (rSafe.strike) anyStrike = true;
        if (rSafe.solvedNow) anyModuleSolved = true;

        const rMorse = BombSim.updateMorsePuzzle(this.morse, inp, out, dtMs);
        if (rMorse.strike) anyStrike = true;
        if (rMorse.solvedNow) anyModuleSolved = true;

        const fourReady = this.patch.solved && this.simon.solved && this.safe.solved && this.morse.solved;
        const rKeypad = BombSim.updateKeypadPuzzle(this.keypad, inp, out, fourReady);
        if (rKeypad.strike) anyStrike = true;
        if (rKeypad.solvedNow) anyModuleSolved = true;

        // Dispatch strike / solve cues
        if (anyStrike) {
          this.strikes++;
          this.strikeFlashMs = 450;
          out.hapticCue = Haptic.STRIKE;
          out.soundCue = Sfx.STRIKE;
        } else if (anyModuleSolved) {
          out.hapticCue = Haptic.MODULE_OK;
          out.soundCue = Sfx.MODULE_OK;
        }

        if (this.strikeFlashMs > 0) {
          this.strikeFlashMs = Math.max(0, this.strikeFlashMs - dtMs);
        }

        // Update CoreS3 screen state
        out.coreScreen.phase = Phase.RUNNING;
        out.coreScreen.strikes = this.strikes;
        const solvedFlags = [
          this.patch.solved,
          this.simon.solved,
          this.safe.solved,
          this.morse.solved,
          this.keypad.solved,
        ];
        out.coreScreen.modulesSolved = solvedFlags;

        // Render Pixels 0..4 (5-LED ZIP Stick = 5 Puzzle Modules status!)
        for (let m = 0; m < 5; m++) {
          if (this.strikeFlashMs > 0) {
            out.stripRgb[m] = [255, 35, 35];          // Brief red flash on strike
          } else if (solvedFlags[m]) {
            out.stripRgb[m] = [30, 235, 90];          // Solved = bright green
          } else {
            out.stripRgb[m] = [36, 20, 6];            // Armed / pending = subtle amber
          }
        }
        const solvedCount = out.coreScreen.modulesSolved.filter(Boolean).length;
        out.coreScreen.statusLine = fourReady ? 'ENTER FINAL PIN' : `MODULES ${solvedCount}/5`;
        out.coreScreen.subLine = this.imu.warningActive
          ? 'HOLD STEADY!'
          : (fourReady ? 'KEYPAD + #' : 'DEFUSE IN PROGRESS');

        // Win / Lose checks
        if (this.keypad.solved && fourReady) {
          this.phase = Phase.DEFUSED;
          out.soundCue = Sfx.DEFUSED;
          out.hapticCue = Haptic.MODULE_OK;
          out.eventLog.push(`*** BOMB DEFUSED with ${out.clockText.slice(0,2)}:${out.clockText.slice(2)} left! ***`);
        } else if (this.strikes >= cfg.MAX_STRIKES || this.remainingMs <= 0) {
          this.phase = Phase.EXPLODED;
          out.soundCue = Sfx.EXPLODED;
          out.hapticCue = Haptic.STRIKE;
          out.eventLog.push(
            this.strikes >= cfg.MAX_STRIKES ? '*** BOOM! 3 strikes reached! ***' : '*** BOOM! Timer expired! ***'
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
