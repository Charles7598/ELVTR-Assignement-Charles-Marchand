"""Inside of the Raw Nova ground zone (designer 2026-11-09, W2-GP-06: original dark-magic runes). Editor tooling only.
Draws a mask texture, centre of the circle at the centre of the image, the circle touching its edges:
  R = what stays still: thin rings, a seven-pointed star, three claws around a slit-pupil eye (the hero is half-dragonkin)
  G = what turns: a band of runes
  B = soft glow of R
Writes <out_dir>/T_GroundZone_Runes.png. The material M_GroundZone draws the thick outline itself.
usage: blender -b --factory-startup --python-exit-code 1 -P make_ground_zone_runes.py -- <out_dir>"""
import bpy, os, sys, math
import numpy as np

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)

SIZE = 2048
AA = 1.5 / (SIZE / 2)   # width of the soft edge, in circle units
xs = (np.arange(SIZE) + 0.5) / SIZE * 2 - 1
X, Y = np.meshgrid(xs, -xs)
R_CH = np.zeros((SIZE, SIZE), dtype=np.float32)
G_CH = np.zeros((SIZE, SIZE), dtype=np.float32)


def stamp(channel, a, b, w0, w1):
    """A stroke from a to b whose half width goes from w0 to w1."""
    margin = max(w0, w1) + AA * 2
    i0 = max(int((1 - max(a[1], b[1]) - margin) / 2 * SIZE), 0)
    i1 = min(int((1 - min(a[1], b[1]) + margin) / 2 * SIZE) + 2, SIZE)
    j0 = max(int((min(a[0], b[0]) - margin + 1) / 2 * SIZE), 0)
    j1 = min(int((max(a[0], b[0]) + margin + 1) / 2 * SIZE) + 2, SIZE)
    if i0 >= i1 or j0 >= j1:
        return
    px, py = X[i0:i1, j0:j1] - a[0], Y[i0:i1, j0:j1] - a[1]
    dx, dy = b[0] - a[0], b[1] - a[1]
    length2 = max(dx * dx + dy * dy, 1e-12)
    t = np.clip((px * dx + py * dy) / length2, 0, 1)
    dist = np.hypot(px - t * dx, py - t * dy)
    width = w0 + (w1 - w0) * t
    value = np.clip((width - dist) / AA + 0.5, 0, 1)
    channel[i0:i1, j0:j1] = np.maximum(channel[i0:i1, j0:j1], value)


def polyline(channel, points, w0, w1=None):
    w1 = w0 if w1 is None else w1
    lengths = [math.dist(p, q) for p, q in zip(points, points[1:])]
    total, run = max(sum(lengths), 1e-9), 0.0
    for p, q, seg in zip(points, points[1:], lengths):
        stamp(channel, p, q, w0 + (w1 - w0) * run / total, w0 + (w1 - w0) * (run + seg) / total)
        run += seg


def ring(channel, radius, width):
    dist = np.abs(np.hypot(X, Y) - radius)
    channel[:] = np.maximum(channel, np.clip((width - dist) / AA + 0.5, 0, 1))


def polar(r, angle):
    return (r * math.cos(angle), r * math.sin(angle))


# --- what stays still ---
ring(R_CH, 0.885, 0.007)
ring(R_CH, 0.640, 0.008)
ring(R_CH, 0.615, 0.003)

STAR_POINTS = 7
STAR_R = 0.60
for k in range(STAR_POINTS):
    a0 = math.pi / 2 + 2 * math.pi * k / STAR_POINTS
    a1 = math.pi / 2 + 2 * math.pi * (k + 2) / STAR_POINTS
    stamp(R_CH, polar(STAR_R, a0), polar(STAR_R, a1), 0.0075, 0.0075)
    # A small barb at each point of the star, toward the centre.
    centre = polar(STAR_R, a0)
    stamp(R_CH, centre, polar(STAR_R - 0.075, a0), 0.016, 0.0)

# Three claws sweeping around the eye: the arm's clawed fingers.
for k in range(3):
    base = math.radians(90 + 120 * k)
    points = []
    for s in range(41):
        t = s / 40
        points.append(polar(0.335 - 0.175 * t ** 1.3, base + math.radians(115) * t))
    polyline(R_CH, points, 0.030, 0.0)
    # A thin echo outside each claw.
    echo = [polar(0.345 - 0.05 * s / 30, base + math.radians(10 + 55 * s / 30)) for s in range(31)]
    polyline(R_CH, echo, 0.006, 0.0)

# A slit-pupil eye in the middle.
EYE_W, EYE_H = 0.125, 0.062
top = [(EYE_W * (2 * s / 40 - 1), EYE_H * (1 - (2 * s / 40 - 1) ** 2)) for s in range(41)]
polyline(R_CH, top, 0.008)
polyline(R_CH, [(x, -y) for x, y in top], 0.008)
pupil = np.clip(1 - np.sqrt((X / 0.018) ** 2 + (Y / 0.052) ** 2), 0, 1) * 40
R_CH[:] = np.maximum(R_CH, np.clip(pupil, 0, 1))

# --- runes: original angular glyphs, in a box from -1 to 1. Each stroke tapers like a cut made with a claw. ---
GLYPHS = [
    [[(-0.5, 1), (0.4, 0.1), (-0.3, -1)], [(0.5, 0.9), (0.05, 0.45)]],
    [[(0, 1), (0, -1)], [(-0.7, 0.55), (0, 0.05), (0.7, 0.55)], [(-0.45, -0.75), (0.45, -0.3)]],
    [[(-0.6, -1), (-0.1, 1), (0.6, -0.3)], [(-0.55, 0.05), (0.3, 0.05)]],
    [[(0.55, 1), (-0.5, 0.35), (0.55, -0.3), (-0.3, -1)]],
    [[(-0.65, 0.85), (0.65, 0.85)], [(0, 0.85), (-0.35, -0.2), (0.3, -1)], [(0.55, 0.1), (0.1, -0.2)]],
    [[(-0.5, -1), (-0.5, 0.7), (0.5, 1)], [(-0.5, 0.05), (0.55, -0.55)]],
    [[(0.1, 1), (-0.6, 0), (0.1, -1), (0.6, -0.1)], [(0.6, 0.65), (0.15, 0.1)]],
    [[(-0.6, 0.9), (0.6, -0.9)], [(0.6, 0.9), (0.1, 0.15)], [(-0.1, -0.15), (-0.6, -0.9)], [(-0.75, 0), (-0.3, 0)], [(0.3, 0), (0.75, 0)]],
]
ORDER = [3, 0, 6, 1, 7, 4, 2, 5, 0, 3, 7, 6, 2, 1, 5, 4, 6, 0, 2]
RUNE_R = 0.757
RUNE_SIZE = 0.078
for index, glyph_id in enumerate(ORDER):
    angle = math.pi / 2 - 2 * math.pi * index / len(ORDER)
    # The top of each rune points outward.
    up = (math.cos(angle), math.sin(angle))
    right = (up[1], -up[0])
    centre = polar(RUNE_R, angle)
    for stroke in GLYPHS[glyph_id]:
        pts = [(centre[0] + (x * right[0] + y * up[0]) * RUNE_SIZE, centre[1] + (x * right[1] + y * up[1]) * RUNE_SIZE) for x, y in stroke]
        polyline(G_CH, pts, 0.0125, 0.003)

# --- glow of the still part ---
SIGMA = SIZE * 0.009
freq = np.fft.fftfreq(SIZE)
gauss = np.exp(-2 * (math.pi * SIGMA) ** 2 * (freq[:, None] ** 2 + freq[None, :] ** 2))
glow = np.real(np.fft.ifft2(np.fft.fft2(R_CH) * gauss))
B_CH = np.clip(glow * 2.2, 0, 1).astype(np.float32)

# --- save (no colour management: these are masks) ---
rgba = np.dstack([R_CH, G_CH, B_CH, np.ones_like(R_CH)])[::-1].ravel()
image = bpy.data.images.new("T_GroundZone_Runes", SIZE, SIZE, alpha=True, float_buffer=False)
image.colorspace_settings.name = "Non-Color"
image.pixels.foreach_set(rgba)
image.filepath_raw = os.path.join(out_dir, "T_GroundZone_Runes.png")
image.file_format = "PNG"
image.save()

# A preview of how it reads, in the game's cyan on a floor-like grey.
mask = np.clip(np.maximum(R_CH, G_CH) + B_CH * 0.35, 0, 1)
inside = (np.hypot(X, Y) < 1).astype(np.float32)
cyan = np.array([0.247, 0.878, 0.816])
floor = np.array([0.42, 0.40, 0.38])
preview = floor[None, None, :] * (1 - (mask * inside)[..., None]) + cyan[None, None, :] * (mask * inside)[..., None]
preview_rgba = np.dstack([preview, np.ones_like(R_CH)])[::-1].ravel()
small = bpy.data.images.new("preview", SIZE, SIZE, alpha=True)
small.colorspace_settings.name = "Non-Color"
small.pixels.foreach_set(preview_rgba.astype(np.float32))
small.scale(900, 900)
small.filepath_raw = os.path.join(out_dir, "preview_runes.png")
small.file_format = "PNG"
small.save()
print("RUNES written", image.filepath_raw)
