"""Wisp texture for the corpse rank aura (designer, 2026-11-11, concept: thin tongues of coloured mist curling up from
the corpse's outline). Editor tooling only.
Writes a 1024x1024 greyscale PNG, a 2x2 atlas of 4 different tongues (sub-UV). Each tongue: an S-curved ribbon, thin
at its root, a little wider in the middle, curling and fading into a point at the top; inside it, soft filaments
(domain-warped ridged noise) so it reads as mist and not as a flat flame. No hard edge anywhere in the frame.
usage: blender -b --factory-startup --python-exit-code 1 -P make_corpse_aura_wisps.py -- <out.png>"""
import bpy, sys
import numpy as np

out = sys.argv[sys.argv.index("--") + 1]
N, F = 1024, 512   # atlas size, frame size


def value_noise(shape, cells, seed):
    r = np.random.default_rng(seed).random((cells[0] + 1, cells[1] + 1))
    y = np.linspace(0, cells[0], shape[0], endpoint=False); x = np.linspace(0, cells[1], shape[1], endpoint=False)
    yi, xi = y.astype(int), x.astype(int); yf, xf = y - yi, x - xi
    yf = yf * yf * (3 - 2 * yf); xf = xf * xf * (3 - 2 * xf)
    a = r[yi][:, xi]; b = r[yi][:, xi + 1]; c = r[yi + 1][:, xi]; d = r[yi + 1][:, xi + 1]
    top = a + (b - a) * xf[None, :]; bot = c + (d - c) * xf[None, :]
    return top + (bot - top) * yf[:, None]


def fbm(shape, base, octaves, seed, ridged=False):
    acc = np.zeros(shape); amp, tot = 1.0, 0.0
    for o in range(octaves):
        n = value_noise(shape, (base[0] * 2 ** o, base[1] * 2 ** o), seed + o * 31)
        if ridged:
            n = (1.0 - np.abs(2.0 * n - 1.0)) ** 3
        acc += amp * n; tot += amp; amp *= 0.5
    return acc / tot


def warp(img, dx, dy):
    h, w = img.shape
    yy, xx = np.mgrid[0:h, 0:w]
    return img[np.clip(yy + dy, 0, h - 1).astype(int), np.clip(xx + dx, 0, w - 1).astype(int)]


def tongue(seed):
    s = (F, F)
    rng = np.random.default_rng(seed)
    fil = fbm(s, (3, 9), 5, seed, ridged=True)          # thin vertical filaments
    soft = fbm(s, (2, 5), 4, seed + 100)
    wx = (fbm(s, (2, 2), 3, seed + 200) - 0.5) * 90
    fil = warp(fil, wx, 0); soft = warp(soft, wx * 0.7, 0)
    yy, xx = np.mgrid[0:F, 0:F] / (F - 1.0)
    up = 1.0 - yy                                        # 0 at the bottom of the frame, 1 at the top
    # S-curved centre line that curls more toward the top
    amp = rng.uniform(0.08, 0.14); freq = rng.uniform(2.2, 3.2); phase = rng.uniform(0, 6.28)
    centre = 0.5 + amp * np.sin(up * freq * np.pi + phase) * up
    # thin root, widest around 40% of the height, a point at the top
    half_width = 0.035 + 0.16 * np.sin(np.clip(up, 0, 1) * np.pi) ** 1.5 * (1.0 - 0.55 * up)
    d = np.abs(xx - centre) / half_width
    body = np.clip(1.0 - d ** 2, 0, 1)
    fade = np.clip(up / 0.08, 0, 1) * np.clip((1.0 - up) / 0.35, 0, 1)   # soft root, long fade at the tip
    v = (0.7 * fil + 0.5 * soft) * body * fade
    v = np.clip((v - 0.05) / 0.55, 0, 1) ** 1.2
    return v


atlas = np.zeros((N, N))
for i in range(4):
    r, c = divmod(i, 2)
    atlas[r * F:(r + 1) * F, c * F:(c + 1) * F] = tongue(23 + i * 19)
print("TONGUE min %.3f max %.3f mean %.3f" % (atlas.min(), atlas.max(), atlas.mean()))

img = bpy.data.images.new("T_CorpseAura_Wisps", N, N, alpha=False, float_buffer=False)
px = np.zeros((N, N, 4), dtype=np.float32)
flip = atlas[::-1, :]
px[..., 0] = px[..., 1] = px[..., 2] = flip; px[..., 3] = 1.0
img.pixels.foreach_set(px.ravel())
img.filepath_raw = out; img.file_format = "PNG"
img.save()
print("TONGUE saved", out)
