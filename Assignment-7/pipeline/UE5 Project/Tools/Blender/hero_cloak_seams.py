"""Where is the cloak welded to the rest of the body? Counts the edges joining cloak and non-cloak vertices by
height band, and renders the seam vertices (red) on the body.
usage: blender -b --factory-startup --python hero_cloak_seams.py -- <fbx> <basecolor.png> <out_dir>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hero_cloak_lib as L

fbx, tex, out = sys.argv[sys.argv.index("--") + 1:]
P = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3)

arm, mesh = L.load_fbx(fbx)
cols = L.vertex_colors_from_texture(mesh, tex)
nb = L.neighbours(mesh)
mask, _ = L.cloth_mask(cols, nb, P)
mw = mesh.matrix_world
z = [(mw @ v.co).z for v in mesh.data.vertices]
zmin, zmax = min(z), max(z)

seam = [False] * len(mask)
bands = {}
for e in mesh.data.edges:
    a, b = e.vertices
    if mask[a] != mask[b]:
        seam[a] = seam[b] = True
        h = int(10 * ((z[a] - zmin) / (zmax - zmin)))
        bands[h] = bands.get(h, 0) + 1
for h in sorted(bands):
    print("SEAM height %d0-%d0%% edges=%d" % (h, h + 1, bands[h]))

L.set_point_colors(mesh, [(1, 0.1, 0.1) if s else ((0.45, 0.6, 0.45) if m else (0.6, 0.6, 0.6)) for s, m in zip(seam, mask)])
cam = L.setup_render(700)
for yaw, tag in ((0, "front"), (180, "back"), (90, "side"), (270, "side2")):
    L.render_view(cam, mesh, os.path.join(out, "seam_%s.png" % tag), yaw)
