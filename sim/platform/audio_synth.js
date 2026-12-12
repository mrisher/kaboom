// ============================================================================
// sim/platform/audio_synth.js — Browser-only WebAudio SFX & Mechanical Relays
// Includes distinct Morse DOT vs DASH crossover audio tones!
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
      gain.gain.exponentialRampToValueAtTime(gainVal, now + 0.006);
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
          tone(220, 0.07, 'square', 0.07, 0.00);
          tone(440, 0.10, 'triangle', 0.08, 0.08);
          break;
        case Sfx.TICK:
          tone(1250, 0.022, 'square', 0.02);
          break;
        case Sfx.DETENT:
          tone(1850, 0.016, 'triangle', 0.05);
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
          tone(920, 0.045, 'sine', 0.06);
          break;
        case Sfx.MORSE_DOT:
          tone(760, 0.07, 'sine', 0.07);
          break;
        case Sfx.MORSE_DASH:
          // Clear lower-pitch tone when hold crosses dot -> dash!
          tone(520, 0.14, 'triangle', 0.08);
          break;
        case Sfx.RELAY_SOFT:
          tone(320, 0.035, 'square', 0.09, 0.00);
          tone(180, 0.030, 'triangle', 0.07, 0.025);
          break;
        case Sfx.RELAY_STAGE:
          tone(190, 0.055, 'sawtooth', 0.11, 0.00);
          tone(110, 0.075, 'square', 0.09, 0.045);
          tone(680, 0.060, 'sine', 0.05, 0.12);
          break;
        case Sfx.STRIKE:
          tone(150, 0.26, 'sawtooth', 0.12, 0.00);
          tone(115, 0.28, 'sawtooth', 0.12, 0.13);
          break;
        case Sfx.DEFUSED:
          tone(190, 0.06, 'square', 0.10, 0.00);
          tone(523, 0.14, 'triangle', 0.09, 0.10);
          tone(784, 0.30, 'triangle', 0.10, 0.24);
          break;
        case Sfx.EXPLODED:
          tone(90, 0.75, 'sawtooth', 0.16, 0.00);
          tone(58, 0.90, 'square', 0.14, 0.08);
          break;
        default:
          break;
      }
    }

    const wavCache = {};

    function playNato(ch) {
      if (muted || !ch) return;
      const file = (ch === '!') ? 'squelch.wav' : `${ch}.wav`;
      const src = `../assets/audio/nato/${file}`;
      try {
        if (!wavCache[file]) {
          wavCache[file] = new Audio(src);
        }
        const a = wavCache[file];
        a.currentTime = 0;
        const p = a.play();
        if (p && typeof p.catch === 'function') {
          p.catch(() => fallbackSpeak(ch));
        }
      } catch (_) {
        fallbackSpeak(ch);
      }
    }

    function fallbackSpeak(ch) {
      if (muted || ch === '!') return;
      if (typeof window !== 'undefined' && window.speechSynthesis) {
        const word = (BombSim.NATO_WORD_NAMES && BombSim.NATO_WORD_NAMES[ch]) || ch;
        const u = new SpeechSynthesisUtterance(word);
        u.rate = 1.05;
        window.speechSynthesis.speak(u);
      }
    }

    return {
      playSound,
      playNato,
      setMuted(m) { muted = !!m; },
      isMuted() { return muted; },
    };
  }

  BombSim.createAudioSynth = createAudioSynth;
})(window);
