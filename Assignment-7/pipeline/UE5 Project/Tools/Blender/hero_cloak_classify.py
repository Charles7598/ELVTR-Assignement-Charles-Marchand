"""Renders the Hero body with its texture colour and with the cloak classification (red = cloth).
usage: blender -b --factory-startup --python hero_cloak_classify.py -- <fbx> <basecolor.png> <out_dir>"""
import os, sys, colorsys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hero_cloak_lib as L

args = sys.argv[sys.argv.index("--") + 1:]
fbx, tex, out = args[0], args[1], args[2]
P = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3)

arm, mesh = L.load_fbx(fbx)
cols = L.vertex_colors_from_texture(mesh, tex)
cam = L.setup_render(700)

# hue histogram, to tune the thresholds
hist = {}
for c in cols:
    hh, ss, vv = colorsys.rgb_to_hsv(*c)
    k = (int(hh * 36) * 10, round(ss, 1), round(vv, 1))
    hist[k] = hist.get(k, 0) + 1
for k, n in sorted(hist.items(), key=lambda kv: -kv[1])[:30]:
    print("HIST hue=%d sat=%.1f val=%.1f n=%d" % (k[0], k[1], k[2], n))

L.set_point_colors(mesh, cols, "tex")
for yaw, tag in ((0, "front"), (180, "back")):
    L.render_view(cam, mesh, os.path.join(out, "tex_%s.png" % tag), yaw)

mask, _ = L.cloth_mask(cols, L.neighbours(mesh), P)
cls = [(1.0, 0.1, 0.1) if m else (0.6, 0.6, 0.6) for m in mask]
print("CLOTH", sum(mask), "of", len(cols))
L.set_point_colors(mesh, cls, "cls")
for yaw, tag in ((0, "front"), (180, "back")):
    L.render_view(cam, mesh, os.path.join(out, "cls_%s.png" % tag), yaw)
