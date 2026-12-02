"""Smoke wisp texture for the Hero arm aura (designer 2026-11-03: "a fluid thing that goes up like smoke", reference:
teal magic residue rising from a necromancer's arm). Editor tooling only.
Writes a 1024x1024 greyscale PNG, a 2x2 atlas of 4 different wisps (sub-UV): domain-warped ridged fractal noise
(filaments), stretched upward, faded out by a soft teardrop mask so each frame has no hard edge.
usage: blender -b --factory-startup --python-exit-code 1 -P make_smoke_wisps.py -- <out.png>"""
import bpy, sys
import numpy as np

out = sys.argv[sys.argv.index("--") + 1]
N, F = 1024, 512   # atlas size, frame size
rng = np.random.default_rng(7)


def value_noise(shape, cells, seed):
    """Smooth tileable value noise: random grid upsampled with smoothstep interpolation."""
    r = np.random.default_rng(seed).random((cells[0] + 1, cells[1] + 1))
    r[-1, :] = r[0, :]; r[:, -1] = r[:, 0]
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
            n = 1.0 - np.abs(2.0 * n - 1.0)
            n = n ** 3
        acc += amp * n; tot += amp; amp *= 0.5
    return acc / tot


def warp(img, dx, dy):
    h, w = img.shape
    yy, xx = np.mgrid[0:h, 0:w]
    sx = np.clip(xx + dx, 0, w - 1).astype(int); sy = np.clip(yy + dy, 0, h - 1).astype(int)
    return img[sy, sx]


def wisp(seed):
    s = (F, F)
    # filaments: ridged noise stretched vertically (fewer cells along Y), then curled by a low-frequency warp
    fil = fbm(s, (3, 7), 5, seed, ridged=True)
    soft = fbm(s, (2, 4), 4, seed + 100)
    wx = (fbm(s, (2, 2), 3, seed + 200) - 0.5) * 140
    wy = (fbm(s, (2, 2), 3, seed + 300) - 0.5) * 60
    fil = warp(fil, wx, wy); soft = warp(soft, wx * 0.6, wy * 0.6)
    v = 0.65 * fil + 0.45 * soft ** 2
    # teardrop mask: wide and dense at the bottom (where it leaves the arm), thin and fading at the top
    yy, xx = np.mgrid[0:F, 0:F] / (F - 1.0)
    up = 1.0 - yy                     # image row 0 = top of the frame
    half_width = 0.42 - 0.22 * up     # narrows going up
    dx = np.abs(xx - 0.5 + 0.06 * np.sin(up * 6.0 + seed)) / half_width
    mask = np.clip(1.0 - dx ** 2, 0, 1) * np.clip(np.sin(np.clip(up, 0, 1) * np.pi) * 1.3, 0, 1) * (1.0 - 0.55 * up)
    v = v * mask
    v = np.clip((v - 0.06) / 0.5, 0, 1) ** 1.4
    return v


atlas = np.zeros((N, N))
for i in range(4):
    r, c = divmod(i, 2)
    atlas[r * F:(r + 1) * F, c * F:(c + 1) * F] = wisp(11 + i * 17)
print("WISP min %.3f max %.3f mean %.3f" % (atlas.min(), atlas.max(), atlas.mean()))

img = bpy.data.images.new("T_ArmSmoke_Wisps", N, N, alpha=False, float_buffer=False)
px = np.zeros((N, N, 4), dtype=np.float32)
flip = atlas[::-1, :]                 # Blender pixel rows start at the bottom
px[..., 0] = px[..., 1] = px[..., 2] = flip; px[..., 3] = 1.0
img.pixels.foreach_set(px.ravel())
img.filepath_raw = out; img.file_format = "PNG"
img.save()
print("WISP saved", out)
