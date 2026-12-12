// ============================================================================
// sim/platform/audio_synth.js — Browser-only WebAudio SFX & Haptic Audio Cue
// Replaced on CoreS3 hardware by M5.Speaker + DRV2605L I2C haptic motor.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createAudioSynth() {
    let ctx = null;
    let muted = false;

    function ensureCtx() {
      if (muted) return null;
      if (!ctx) {
        const AC = window.AudioContext || window.webkitAudioContext;
        if (!AC) return null;
        ctx = new AC();
      }
      if (ctx.state === 'suspended') ctx.resume();
      return ctx;
    }

    function tone(freq, durS, type = 'sine', gainVal = 0.08, delayS = 0) {
      const c = ensureCtx();
      if (!c) return;
      const now = c.currentTime + delayS;
      const osc = c.createOscillator();
      const gain = c.createGain();
      osc.type = type;
      osc.frequency.setValueAtTime(freq, now);
      gain.gain.setValueAtTime(0.0001, now);
      gain.gain.exponentialRampToValueAtTime(gainVal, now + 0.008);
      gain.gain.exponentialRampToValueAtTime(0.0001, now + durS);
      osc.connect(gain);
      gain.connect(c.destination);
      osc.start(now);
      osc.stop(now + durS + 0.02);
    }

    function playSound(cue) {
      const Sfx = BombSim.SoundEffect;
      switch (cue) {
        case Sfx.ARM_OPEN:
          tone(440, 0.10, 'triangle', 0.09, 0.00);
          tone(660, 0.14, 'triangle', 0.09, 0.11);
          break;
        case Sfx.TICK:
          tone(1200, 0.025, 'square', 0.02);
          break;
        case Sfx.DETENT:
          tone(1800, 0.018, 'triangle', 0.05);
          break;
        case Sfx.SIMON_R:
          tone(330, 0.22, 'sine', 0.10);
          break;
        case Sfx.SIMON_Y:
          tone(440, 0.22, 'sine', 0.10);
          break;
        case Sfx.SIMON_B:
          tone(554, 0.22, 'sine', 0.10);
          break;
        case Sfx.KEY_BEEP:
          tone(920, 0.05, 'sine', 0.06);
          break;
        case Sfx.MORSE_TONE:
          tone(700, 0.09, 'sine', 0.07);
          break;
        case Sfx.MODULE_OK:
          tone(523, 0.10, 'triangle', 0.09, 0.00);
          tone(659, 0.10, 'triangle', 0.09, 0.10);
          tone(784, 0.18, 'triangle', 0.10, 0.20);
          break;
        case Sfx.STRIKE:
          tone(150, 0.28, 'sawtooth', 0.12, 0.00);
          tone(120, 0.30, 'sawtooth', 0.12, 0.14);
          break;
        case Sfx.DEFUSED:
          tone(523, 0.12, 'triangle', 0.10, 0.00);
          tone(659, 0.12, 'triangle', 0.10, 0.12);
          tone(784, 0.12, 'triangle', 0.10, 0.24);
          tone(1046, 0.35, 'triangle', 0.12, 0.36);
          break;
        case Sfx.EXPLODED:
          tone(95, 0.70, 'sawtooth', 0.16, 0.00);
          tone(62, 0.90, 'square', 0.14, 0.08);
          break;
        default:
          break;
      }
    }

    return {
      playSound,
      setMuted(m) { muted = !!m; },
      isMuted() { return muted; },
    };
  }

  BombSim.createAudioSynth = createAudioSynth;
})(window);
