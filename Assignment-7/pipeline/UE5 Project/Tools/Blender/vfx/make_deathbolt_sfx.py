"""Placeholder Deathbolt impact sound (W1-VFX-07), until the Sound Designer brings a real one. Editor tooling only.
0.45 s mono 48 kHz: a low pitched-down thump (120 -> 45 Hz) under a short burst of crackling filtered noise.
usage: blender -b --factory-startup --python-exit-code 1 -P make_deathbolt_sfx.py -- <out.wav>"""
import sys, wave
import numpy as np

out = sys.argv[sys.argv.index("--") + 1]
SR, DUR = 48000, 0.45
t = np.arange(int(SR * DUR)) / SR
rng = np.random.default_rng(3)

freq = 45 + 75 * np.exp(-t * 18)                       # pitch drops fast
thump = np.sin(2 * np.pi * np.cumsum(freq) / SR) * np.exp(-t * 9)
noise = rng.standard_normal(t.size)
noise = np.convolve(noise, np.ones(6) / 6, mode="same")  # soften the hiss
crackle = noise * (rng.random(t.size) < 0.25) * np.exp(-t * 22)
sig = 0.85 * thump + 0.45 * crackle
sig[:48] *= np.linspace(0, 1, 48)                        # no click at the start
sig = sig / np.max(np.abs(sig)) * 0.9

with wave.open(out, "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((sig * 32767).astype(np.int16).tobytes())
print("SFX written", out, t.size)
