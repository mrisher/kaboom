#!/usr/bin/env python3
"""
Generate 26 spoken NATO phonetic alphabet WAV files (A.wav .. Z.wav) plus
squelch.wav in assets/audio/nato/ using macOS `say` + `afconvert`.

Output format: 16 kHz, 16-bit signed mono PCM WAV (~15-25 KB per word,
~550 KB total) — ready to copy straight to the M5Stack CoreS3 microSD card
(/nato/A.wav .. /nato/Z.wav) AND played directly by sim/index.html!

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
VOICE = "Daniel"   # Crisp British English dispatcher voice
RATE_WPM = "175"

# Slight phonetic spelling nudges where TTS pronounces clearer
NATO_WORDS = [
    ("A", "Alpha"),
    ("B", "Bravo"),
    ("C", "Charlie"),
    ("D", "Delta"),
    ("E", "Echo"),
    ("F", "Foxtrot"),
    ("G", "Golf"),
    ("H", "Hotel"),
    ("I", "India"),
    ("J", "Juliet"),
    ("K", "Kilo"),
    ("L", "Lima"),
    ("M", "Mike"),
    ("N", "November"),
    ("O", "Oscar"),
    ("P", "Papa"),
    ("Q", "Quebec"),
    ("R", "Romeo"),
    ("S", "Sierra"),
    ("T", "Tango"),
    ("U", "Uniform"),
    ("V", "Victor"),
    ("W", "Whiskey"),
    ("X", "X-Ray"),
    ("Y", "Yankee"),
    ("Z", "Zulu"),
]


def apply_radio_filter(samples, sr=16000):
    """Apply gentle 300 Hz - 3.4 kHz walkie-talkie bandpass + normalize + trim silence."""
    # Trim leading/trailing near-silence so inter-word pauses are tightly controlled
    peak = max((abs(s) for s in samples), default=1)
    thresh = max(180, int(peak * 0.025))
    start = 0
    while start < len(samples) and abs(samples[start]) < thresh:
        start += 1
    end = len(samples) - 1
    while end > start and abs(samples[end]) < thresh:
        end -= 1
    pad = int(sr * 0.03)
    trimmed = samples[max(0, start - pad):min(len(samples), end + pad)]
    if not trimmed:
        return samples

    # Simple 1-pole HPF (~300 Hz) + 1-pole LPF (~3400 Hz) for crisp comms-radio character
    rc_hp = 1.0 / (2.0 * math.pi * 300.0)
    dt = 1.0 / sr
    a_hp = rc_hp / (rc_hp + dt)

    rc_lp = 1.0 / (2.0 * math.pi * 3400.0)
    a_lp = dt / (rc_lp + dt)

    hp_out = 0.0
    prev_in = 0.0
    lp_out = 0.0
    filtered = []
    for s in trimmed:
        x = float(s)
        hp_out = a_hp * (hp_out + x - prev_in)
        prev_in = x
        lp_out = lp_out + a_lp * (hp_out - lp_out)
        filtered.append(lp_out)

    # Normalize to ~82% full scale + tiny subtle radio floor hiss
    fpeak = max((abs(v) for v in filtered), default=1.0)
    gain = (32767.0 * 0.82) / max(fpeak, 1.0)
    rng = random.Random(42)
    out = []
    n = len(filtered)
    fade = min(int(sr * 0.012), n // 4)
    for i, v in enumerate(filtered):
        env = 1.0
        if i < fade:
            env = i / float(fade)
        elif i >= n - fade:
            env = (n - 1 - i) / float(fade)
        hiss = rng.uniform(-160.0, 160.0)
        val = int(max(-32767, min(32767, (v * gain + hiss) * env)))
        out.append(val)
    return out


def generate_squelch(path, sr=16000):
    """Short 110 ms tactical radio roger-beep / squelch cue between pairs."""
    n = int(sr * 0.11)
    rng = random.Random(1337)
    samples = []
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n)))
        tone = math.sin(2.0 * math.pi * 1350.0 * t) * 5200.0
        noise = rng.uniform(-1800.0, 1800.0)
        val = int(max(-32767, min(32767, (tone + noise) * env)))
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
        for letter, word in NATO_WORDS:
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

            processed = apply_radio_filter(samples, 16000)
            with wave.open(out_wav, "wb") as wf:
                wf.setnchannels(1)
                wf.setsampwidth(2)
                wf.setframerate(16000)
                wf.writeframes(struct.pack(f"<{len(processed)}h", *processed))

            sz = os.path.getsize(out_wav)
            total_bytes += sz
            print(f"  {letter}.wav ({word:8s}): {sz/1024:5.1f} KB ({len(processed)/16000:.2f}s)")

    sq_path = os.path.join(OUT_DIR, "squelch.wav")
    generate_squelch(sq_path)
    total_bytes += os.path.getsize(sq_path)
    print(f"Generated 26 NATO WAVs + squelch.wav in {OUT_DIR} ({total_bytes/1024:.1f} KB total)")


if __name__ == "__main__":
    main()
