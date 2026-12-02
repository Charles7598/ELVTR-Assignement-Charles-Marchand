"""Rot veins texture (designer 2026-11-13, W2-GP-46 follow-up: veins like the concept art, with an outline).
Branching cracks drawn from two Voronoi networks (big cracks and finer branches), bent by a smooth warp so they look
organic, tileable. Editor tooling only; Blender is used only for its Python with numpy.
  R = the bright core of each crack (thin), G = its dark outline (a wider band around the core).
Writes <out_dir>/T_Rot_Veins.png (1024 px) and <out_dir>/preview_rot_veins.png (cyan core on a dark outline, to look at).
usage: blender -b --factory-startup --python-exit-code 1 -P make_rot_veins.py -- <out_dir>"""
import bpy, sys, os
import numpy as np

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
N = 1024
rng = np.random.default_rng(23)

# (cells, core width, outline width, weight): wide main cracks, then finer branches.
NETWORKS = ((14, 0.0045, 0.020, 1.0), (40, 0.0025, 0.010, 0.75))
WARP = 0.035  # how much the cracks bend (fraction of the tile)


def smooth_noise(cells, seed):
    """Tileable value noise in [0,1], N x N."""
    r = np.random.default_rng(seed).random((cells + 1, cells + 1))
    r[-1, :] = r[0, :]
    r[:, -1] = r[:, 0]
    t = np.linspace(0, cells, N, endpoint=False)
    i = t.astype(int)
    f = t - i
    f = f * f * (3 - 2 * f)
    a = r[i][:, i]; b = r[i][:, i + 1]; c = r[i + 1][:, i]; d = r[i + 1][:, i + 1]
    top = a + (b - a) * f[None, :]
    bot = c + (d - c) * f[None, :]
    return top + (bot - top) * f[:, None]


ys, xs = np.meshgrid(np.linspace(0, 1, N, endpoint=False), np.linspace(0, 1, N, endpoint=False), indexing="ij")
# Bend the space so the cracks wander instead of being straight Voronoi edges.
wx = xs + WARP * (smooth_noise(6, 1) - 0.5) * 2 + 0.5 * WARP * (smooth_noise(13, 2) - 0.5) * 2
wy = ys + WARP * (smooth_noise(6, 3) - 0.5) * 2 + 0.5 * WARP * (smooth_noise(13, 4) - 0.5) * 2

core = np.zeros((N, N), dtype=np.float32)
outline = np.zeros((N, N), dtype=np.float32)
for k, (cells, w_core, w_out, weight) in enumerate(NETWORKS):
    pts = rng.random((cells, 2))
    f1 = np.full((N, N), 9.0, dtype=np.float32)
    f2 = np.full((N, N), 9.0, dtype=np.float32)
    for (px, py) in pts:
        for ox in (-1, 0, 1):
            for oy in (-1, 0, 1):
                d = np.sqrt((wx - (px + ox)) ** 2 + (wy - (py + oy)) ** 2).astype(np.float32)
                closer = d < f1
                f2 = np.where(closer, f1, np.minimum(f2, d))
                f1 = np.where(closer, d, f1)
    edge = f2 - f1  # 0 on a crack
    # Cracks thin out and stop along their length (a second noise), so they read as branches with loose ends.
    n = smooth_noise(5 + k * 4, 10 + k)
    lo, hi = ((0.25, 0.5), (0.4, 0.65))[k]
    keep = np.clip((n - lo) / (hi - lo), 0, 1)
    keep = keep * keep * (3 - 2 * keep)
    taper = 0.3 + 0.7 * keep
    core = np.maximum(core, weight * keep * np.exp(-(edge / (w_core * taper)) ** 2))
    outline = np.maximum(outline, weight * keep * np.exp(-(edge / (w_out * taper)) ** 2))
    print("ROTVEINS network %d: %d cells" % (k, cells))

core = np.clip(core, 0, 1)
outline = np.clip(np.maximum(outline, core), 0, 1)


def save_png(name, rgb):
    img = bpy.data.images.new(name, N, N, alpha=False)
    px = np.ones((N, N, 4), dtype=np.float32)
    px[..., :3] = rgb
    img.pixels.foreach_set(px[::-1].ravel())  # Blender stores rows bottom-up
    img.filepath_raw = os.path.join(out_dir, name + ".png")
    img.file_format = "PNG"
    img.save()


tex = np.zeros((N, N, 3), dtype=np.float32)
tex[..., 0] = core
tex[..., 1] = outline
save_png("T_Rot_Veins", tex)

# Preview: cyan core over a deep-shadow outline on a grey body.
cyan = np.array([0.25, 0.88, 0.82]); shadow = np.array([0.02, 0.05, 0.06]); body = np.array([0.35, 0.33, 0.30])
prev = body * (1 - outline[..., None]) + shadow * outline[..., None]
prev = prev * (1 - core[..., None]) + cyan * core[..., None]
save_png("preview_rot_veins", prev.astype(np.float32))
print("ROTVEINS core mean %.3f outline mean %.3f" % (core.mean(), outline.mean()))
