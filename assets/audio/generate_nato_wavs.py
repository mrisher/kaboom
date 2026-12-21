#!/usr/bin/env python3
"""
Generate 36 vintage shortwave Numbers-Station NATO phonetic & digit WAV files
(A.wav .. Z.wav, 0.wav .. 9.wav) plus squelch.wav and chime.wav in assets/audio/nato/.

DSP Chain for authentic old-time AM / Numbers Station radio character:
  1. Tight trim + 2-stage narrow AM bandpass (420 Hz - 2650 Hz)
  2. Blended lo-fi 8 kHz zero-order-hold decimation (vintage comms crunch)
  3. Warm vacuum-tube / carbon-mic soft-clipping overdrive (tanh)
  4. Slow ionospheric QSB amplitude flutter (~3.8 Hz) + band-limited AM
     static floor + intermittent atmospheric crackle pops

Output format: 16 kHz, 16-bit signed mono PCM WAV (~13-27 KB per word)
Ready for CoreS3 onboard LittleFS / microSD (/nato/) AND HTML simulator playback!

Run:
  python3 assets/audio/generate_nato_wavs.py
"""
import math
import os
import random
import struct
import subprocess
import tempfile
import wave

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "nato")
VOICE = "Daniel"
RATE_WPM = "168"  # Slightly more deliberate numbers-station cadence

NATO_WORDS = [
    ("A", "Alpha"),    ("B", "Bravo"),    ("C", "Charlie"),  ("D", "Delta"),
    ("E", "Echo"),     ("F", "Foxtrot"),  ("G", "Golf"),     ("H", "Hotel"),
    ("I", "India"),    ("J", "Juliet"),   ("K", "Kilo"),     ("L", "Lima"),
    ("M", "Mike"),     ("N", "November"), ("O", "Oscar"),    ("P", "Papa"),
    ("Q", "Quebec"),   ("R", "Romeo"),    ("S", "Sierra"),   ("T", "Tango"),
    ("U", "Uniform"),  ("V", "Victor"),   ("W", "Whiskey"),  ("X", "X-Ray"),
    ("Y", "Yankee"),   ("Z", "Zulu"),
    ("0", "Zero"),     ("1", "One"),      ("2", "Two"),      ("3", "Three"),
    ("4", "Four"),     ("5", "Five"),     ("6", "Six"),      ("7", "Seven"),
    ("8", "Eight"),    ("9", "Nine"),
]


def one_pole_hpf(samples, cutoff_hz, sr):
    rc = 1.0 / (2.0 * math.pi * cutoff_hz)
    dt = 1.0 / sr
    a = rc / (rc + dt)
    out = []
    y = 0.0
    prev_x = 0.0
    for x in samples:
        y = a * (y + x - prev_x)
        prev_x = x
        out.append(y)
    return out


def one_pole_lpf(samples, cutoff_hz, sr):
    rc = 1.0 / (2.0 * math.pi * cutoff_hz)
    dt = 1.0 / sr
    a = dt / (rc + dt)
    out = []
    y = 0.0
    for x in samples:
        y = y + a * (x - y)
        out.append(y)
    return out


def apply_vintage_shortwave_fx(samples, seed_num, sr=16000):
    """Heavy vintage AM / Numbers Station radio distortion while preserving speech clarity."""
    peak = max((abs(s) for s in samples), default=1)
    thresh = max(180, int(peak * 0.025))
    start = 0
    while start < len(samples) and abs(samples[start]) < thresh:
        start += 1
    end = len(samples) - 1
    while end > start and abs(samples[end]) < thresh:
        end -= 1
    pad = int(sr * 0.04)
    trimmed = [float(s) for s in samples[max(0, start - pad):min(len(samples), end + pad)]]
    if not trimmed:
        return samples

    # 1. Pre-normalize before distortion
    tpeak = max((abs(v) for v in trimmed), default=1.0)
    sig = [v / tpeak for v in trimmed]

    # 2. Steep 2-pole narrow AM bandpass (420 Hz - 2650 Hz; 25% clearer than original)
    sig = one_pole_hpf(sig, 420.0, sr)
    sig = one_pole_hpf(sig, 420.0, sr)
    sig = one_pole_lpf(sig, 2650.0, sr)
    sig = one_pole_lpf(sig, 2650.0, sr)

    # 3. Re-normalize and apply warm tube/carbon-mic overdrive (-25% distortion)
    bpeak = max((abs(v) for v in sig), default=1.0)
    driven = []
    for i, v in enumerate(sig):
        x = (v / bpeak) * 2.55
        # Slight asymmetric saturation adds even-order tube warmth + AM crunch
        y = math.tanh(x + 0.135 * x * x)
        # Subtle ionospheric QSB flutter (~3.8 Hz, -25% depth)
        t = i / float(sr)
        qsb = 0.895 + 0.105 * math.sin(2.0 * math.pi * 3.8 * t + seed_num)
        driven.append(y * qsb)

    # 4. Blended 8 kHz lo-fi decimation (75% ZOH / 25% clean) + post-LPF
    crunched = [0.75 * driven[i - (i % 2)] + 0.25 * driven[i] for i in range(len(driven))]
    crunched = one_pole_lpf(crunched, 2900.0, sr)

    # 5. Band-limited AM static hiss + intermittent atmospheric crackle pops (-25%)
    rng = random.Random(1000 + seed_num * 37)
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(len(crunched))]
    radio_noise = one_pole_hpf(one_pole_lpf(raw_noise, 2400.0, sr), 550.0, sr)
    npeak = max((abs(v) for v in radio_noise), default=1.0)

    out = []
    n = len(crunched)
    fade = min(int(sr * 0.015), n // 4)
    cpeak = max((abs(v) for v in crunched), default=1.0)
    crackle_left = 0
    for i in range(n):
        env = 1.0
        if i < fade:
            env = i / float(fade)
        elif i >= n - fade:
            env = (n - 1 - i) / float(fade)

        voice = (crunched[i] / cpeak) * 0.82
        hiss = (radio_noise[i] / npeak) * 0.062

        # Occasional sharp atmospheric crackle spike (-25% amplitude & rate)
        crackle = 0.0
        if crackle_left > 0:
            crackle = rng.uniform(-0.21, 0.21)
            crackle_left -= 1
        elif rng.random() < 0.00135:
            crackle_left = rng.randint(2, 6)

        mixed = (voice + hiss + crackle) * env
        val = int(max(-32767, min(32767, mixed * 32767.0)))
        out.append(val)
    return out


def generate_squelch(path, sr=16000):
    """Authentic 140 ms HF radio squelch tail burst."""
    n = int(sr * 0.14)
    rng = random.Random(1337)
    raw = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    bp = one_pole_hpf(one_pole_lpf(raw, 2600.0, sr), 700.0, sr)
    bpeak = max((abs(v) for v in bp), default=1.0)
    samples = []
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n))) ** 0.7
        # Sweeping shortwave squelch chirp + filtered noise burst (-25% noise)
        chirp = math.sin(2.0 * math.pi * (1750.0 - 520.0 * (i / float(n))) * t) * 0.28
        noise = (bp[i] / bpeak) * 0.34
        val = int(max(-32767, min(32767, (chirp + noise) * env * 28000.0)))
        samples.append(val)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(struct.pack(f"<{len(samples)}h", *samples))


def generate_chime(path, sr=16000):
    """Eerie 3-note Numbers Station interval chime (played before repeating 3-word phrase)."""
    notes = [(660.0, 0.14), (880.0, 0.14), (587.3, 0.22)]
    rng = random.Random(2026)
    samples = []
    for freq, dur in notes:
        n = int(sr * dur)
        for i in range(n):
            t = i / float(sr)
            env = math.exp(-t * 6.5) * min(1.0, i / 120.0)
            sig = math.tanh(1.65 * (math.sin(2.0 * math.pi * freq * t) + 0.14 * math.sin(6.0 * math.pi * freq * t)))
            hiss = rng.uniform(-0.022, 0.022)
            val = int(max(-32767, min(32767, (sig * 0.45 * env + hiss) * 32767.0)))
            samples.append(val)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(struct.pack(f"<{len(samples)}h", *samples))


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    total_bytes = 0
    with tempfile.TemporaryDirectory() as tmpdir:
        for idx, (letter, word) in enumerate(NATO_WORDS):
            aiff_path = os.path.join(tmpdir, f"{letter}.aiff")
            raw_wav = os.path.join(tmpdir, f"{letter}_raw.wav")
            out_wav = os.path.join(OUT_DIR, f"{letter}.wav")

            subprocess.run(["/usr/bin/say", "-v", VOICE, "-r", RATE_WPM, "-o", aiff_path, word], check=True)
            subprocess.run(
                ["/usr/bin/afconvert", "-f", "WAVE", "-d", "LEI16@16000", "-c", "1", aiff_path, raw_wav],
                check=True,
            )
            with wave.open(raw_wav, "rb") as rf:
                frames = rf.readframes(rf.getnframes())
                samples = list(struct.unpack(f"<{len(frames)//2}h", frames))

            processed = apply_vintage_shortwave_fx(samples, idx + 1, 16000)
            with wave.open(out_wav, "wb") as wf:
                wf.setnchannels(1)
                wf.setsampwidth(2)
                wf.setframerate(16000)
                wf.writeframes(struct.pack(f"<{len(processed)}h", *processed))

            sz = os.path.getsize(out_wav)
            total_bytes += sz
            print(f"  {letter}.wav ({word:8s}): {sz/1024:5.1f} KB ({len(processed)/16000:.2f}s)")

    sq_path = os.path.join(OUT_DIR, "squelch.wav")
    ch_path = os.path.join(OUT_DIR, "chime.wav")
    generate_squelch(sq_path)
    generate_chime(ch_path)
    total_bytes += os.path.getsize(sq_path) + os.path.getsize(ch_path)
    print(f"Generated {len(NATO_WORDS)} vintage shortwave NATO/digit WAVs + squelch.wav + chime.wav ({total_bytes/1024:.1f} KB total)")


if __name__ == "__main__":
    main()
