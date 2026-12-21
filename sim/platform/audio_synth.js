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

    function playSound(cue, strikes = 0, maxStrikes = 5) {
      const Sfx = BombSim.SoundEffect;
      switch (cue) {
        case Sfx.ARM_OPEN:
          tone(220, 0.07, 'square', 0.07, 0.00);
          tone(440, 0.10, 'triangle', 0.08, 0.08);
          break;
        case Sfx.TICK: {
          const frac = Math.min(1, strikes / Math.max(1, maxStrikes - 1));
          tone(1100 + frac * 500, 0.012 + frac * 0.016, 'square', 0.009 + frac * 0.055);
          break;
        }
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
        case Sfx.HOLE_DROP:
          // Steel ball "thunking" down a well: quick pitch fall + woodblock knock
          tone(240, 0.10, 'triangle', 0.10, 0.00);
          tone(120, 0.13, 'sine', 0.11, 0.045);
          break;
        case Sfx.SLIDER_LOCK:
          // Electromagnetic brake clunk + confirmation chirp
          tone(300, 0.045, 'square', 0.10, 0.00);
          tone(1180, 0.075, 'sine', 0.075, 0.055);
          break;
        default:
          break;
      }
    }

    const wavCache = {};
    let radioNodes = null;

    function ensureRadioNodes() {
      const c = ensureCtx();
      if (!c) return null;
      if (radioNodes) return radioNodes;

      // 2-second looping band-limited AM shortwave static bed
      const len = c.sampleRate * 2;
      const buf = c.createBuffer(1, len, c.sampleRate);
      const data = buf.getChannelData(0);
      for (let i = 0; i < len; i++) {
        // Subtle atmospheric crackle spikes mixed with white noise
        const spike = (Math.random() < 0.0012) ? (Math.random() * 2 - 1) * 1.8 : 0;
        data[i] = Math.max(-1, Math.min(1, (Math.random() * 2 - 1) * 0.6 + spike));
      }
      const noiseSrc = c.createBufferSource();
      noiseSrc.buffer = buf;
      noiseSrc.loop = true;

      const bp = c.createBiquadFilter();
      bp.type = 'bandpass';
      bp.frequency.value = 1280;
      bp.Q.value = 1.5;

      const noiseGain = c.createGain();
      noiseGain.gain.value = 0.0001;

      noiseSrc.connect(bp);
      bp.connect(noiseGain);
      noiseGain.connect(c.destination);
      noiseSrc.start();

      // Movie-style heterodyne tuning beat-frequency sine wave
      const hetOsc = c.createOscillator();
      hetOsc.type = 'sine';
      hetOsc.frequency.value = 960;

      const hetGain = c.createGain();
      hetGain.gain.value = 0.0001;

      hetOsc.connect(hetGain);
      hetGain.connect(c.destination);
      hetOsc.start();

      radioNodes = { noiseGain, hetOsc, hetGain, active: false };
      return radioNodes;
    }

    function playTuningSquelch(dist) {
      const c = ensureCtx();
      if (!c) return;
      const now = c.currentTime;
      // Short sweeping sine heterodyne glide ("weeeoop" as dial passes carriers!)
      const osc = c.createOscillator();
      const g = c.createGain();
      osc.type = 'sine';
      const fStart = 620 + ((dist * 317) % 1250);
      const fEnd = Math.max(240, fStart + (dist % 2 === 0 ? -420 : 390));
      osc.frequency.setValueAtTime(fStart, now);
      osc.frequency.exponentialRampToValueAtTime(fEnd, now + 0.095);
      g.gain.setValueAtTime(0.0001, now);
      g.gain.linearRampToValueAtTime(0.032, now + 0.015);
      g.gain.exponentialRampToValueAtTime(0.0001, now + 0.105);
      osc.connect(g);
      g.connect(c.destination);
      osc.start(now);
      osc.stop(now + 0.115);
    }

    function updateRadioTuner(active, signal, dist, dialMoved) {
      if (!active || muted) {
        if (radioNodes && radioNodes.active && ctx) {
          const now = ctx.currentTime;
          radioNodes.noiseGain.gain.setTargetAtTime(0.0001, now, 0.04);
          radioNodes.hetGain.gain.setTargetAtTime(0.0001, now, 0.04);
          radioNodes.active = false;
        }
        return;
      }
      const r = ensureRadioNodes();
      if (!r || !ctx) return;
      r.active = true;
      const now = ctx.currentTime;

      // Static bed: loud off-station (~0.085), soft vintage crackle when locked (~0.014)
      const targetNoise = dist === 0 ? 0.014 : (dist === 1 ? 0.048 : (dist === 2 ? 0.068 : 0.085));
      r.noiseGain.gain.setTargetAtTime(targetNoise, now, 0.05);

      // Heterodyne carrier beat-note whistle: sweeps down to zero-beat on lock!
      let targetHetFreq = 1850;
      let targetHetGain = 0.0001;
      if (dist === 0) {
        targetHetFreq = 85;
        targetHetGain = 0.0001; // Zero-beat lock!
      } else if (dist === 1) {
        targetHetFreq = 440;
        targetHetGain = 0.044;
      } else if (dist === 2) {
        targetHetFreq = 960;
        targetHetGain = 0.032;
      } else if (dist === 3) {
        targetHetFreq = 1540;
        targetHetGain = 0.018;
      }
      r.hetOsc.frequency.setTargetAtTime(targetHetFreq, now, 0.04);
      r.hetGain.gain.setTargetAtTime(targetHetGain, now, 0.04);

      if (dialMoved && dist > 0) {
        playTuningSquelch(dist);
      }
    }

    function playNato(ch, signalStrength = 1.0) {
      if (muted || !ch) return;
      const file = (ch === '!') ? 'squelch.wav' : ((ch === '~') ? 'chime.wav' : `${ch}.wav`);
      const src = `../assets/audio/nato/${file}`;
      const vol = (ch === '!') ? 0.72 : Math.max(0.10, Math.min(1.0, signalStrength * signalStrength));
      try {
        if (!wavCache[file]) {
          wavCache[file] = new Audio(src);
        }
        const a = wavCache[file];
        a.volume = vol;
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
      if (muted || ch === '!' || ch === '~') return;
      if (typeof window !== 'undefined' && window.speechSynthesis) {
        const word = (BombSim.NATO_WORD_NAMES && BombSim.NATO_WORD_NAMES[ch]) || ch;
        const u = new SpeechSynthesisUtterance(word);
        u.rate = 0.95;
        window.speechSynthesis.speak(u);
      }
    }

    return {
      playSound,
      playNato,
      updateRadioTuner,
      setMuted(m) {
        muted = !!m;
        if (muted) updateRadioTuner(false, 0, 12, false);
      },
      isMuted() { return muted; },
    };
  }

  BombSim.createAudioSynth = createAudioSynth;
})(window);
