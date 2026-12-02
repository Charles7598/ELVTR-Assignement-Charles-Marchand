"""Meshes of the army order markers (designer, 2026-11-19, W2-UI-12, from the concept). Editor tooling only.
Z up, metres. Vertex colour R = glow mask (the game's glow material multiplies its colour and opacity by it), so a
piece fades where R is low. Writes to <out_dir>:
- SM_OrderBanner: a pole (foot at the origin, 2 m) with a tattered spectral banner hanging from a crossbar and a gold
  spear tip; material slot 0 "Glow" (pole, cloth), slot 1 "Gold" (tip, crossbar ends).
- SM_OrderBlade: one long curved spectral blade along +Z, hilt at the origin, 1.6 m, flat in the YZ plane.
- SM_OrderChevron: a thick chevron pointing down (-Z), 0.5 m wide, flat in the YZ plane, centred on the origin.
- SM_OrderPillar: an open tube 1 m wide and 1 m tall (foot at the origin), R = 1 at the foot fading to 0 at the top.
- SM_OrderDot: a small round dot, 1 m across (the game scales it down).
usage: blender -b --factory-startup --python-exit-code 1 -P make_order_markers.py -- <out_dir>"""
import bpy, bmesh, sys, os, math

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)


class Builder:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.col = self.bm.loops.layers.color.new("Col")
        self.glow = {}
        self.mat_of = {}

    def v(self, p, g=1.0):
        vert = self.bm.verts.new(p)
        self.glow[vert] = g
        return vert

    def f(self, vs, mat=0):
        try:
            fc = self.bm.faces.new(vs)
            self.mat_of[fc] = mat
            return fc
        except ValueError:
            return None

    def finish(self, materials=("Glow",), smooth=False):
        bm = self.bm
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        for fc in bm.faces:
            fc.smooth = smooth
            fc.material_index = self.mat_of.get(fc, 0)
            for loop in fc.loops:
                g = self.glow.get(loop.vert, 1.0)
                loop[self.col] = (g, 0.0, 0.0, 1.0)
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for m in materials:
            me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        obj = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(obj)
        for o in bpy.context.scene.objects:
            o.select_set(False)
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
        bpy.ops.object.mode_set(mode="OBJECT")
        fbx = os.path.join(out_dir, self.name + ".fbx")
        bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, mesh_smooth_type="FACE", use_mesh_modifiers=True,
                                 axis_forward="-Z", axis_up="Y", apply_unit_scale=True, add_leaf_bones=False,
                                 colors_type="LINEAR", bake_space_transform=False)
        zs = [v.co.z for v in me.vertices]
        print("ORDER %s verts %d z %.2f..%.2f" % (self.name, len(me.vertices), min(zs), max(zs)))
        obj.select_set(False)
        return obj


def box(b, cx, cy, cz, sx, sy, sz, g=1.0, mat=0):
    """An axis-aligned box centred on (cx, cy, cz), half sizes (sx, sy, sz)."""
    p = [b.v((cx + dx * sx, cy + dy * sy, cz + dz * sz), g) for dz in (-1, 1) for dy in (-1, 1) for dx in (-1, 1)]
    for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
        b.f([p[i] for i in q], mat)


def tube(b, x, y, z0, z1, r, sides=8, g0=1.0, g1=1.0, mat=0, caps=True):
    bottom = [b.v((x + r * math.cos(2 * math.pi * i / sides), y + r * math.sin(2 * math.pi * i / sides), z0), g0) for i in range(sides)]
    top = [b.v((x + r * math.cos(2 * math.pi * i / sides), y + r * math.sin(2 * math.pi * i / sides), z1), g1) for i in range(sides)]
    for i in range(sides):
        j = (i + 1) % sides
        b.f([bottom[i], bottom[j], top[j], top[i]], mat)
    if caps:
        b.f(list(reversed(bottom)), mat)
        b.f(top, mat)


# --- Banner ---
b = Builder("SM_OrderBanner")
POLE = 2.0
tube(b, 0, 0, 0.0, POLE, 0.022, g0=0.5, g1=0.9)
# Gold spear tip: a four-sided point with a little guard.
base = [b.v((0.05 * math.cos(a), 0.05 * math.sin(a), POLE), 1.0) for a in (0, math.pi / 2, math.pi, 3 * math.pi / 2)]
tip = b.v((0, 0, POLE + 0.28), 1.0)
for i in range(4):
    b.f([base[i], base[(i + 1) % 4], tip], 1)
b.f(list(reversed(base)), 1)
box(b, 0, 0, POLE - 0.04, 0.09, 0.02, 0.02, 1.0, 1)
# Crossbar, gold-tipped.
BAR_Z = POLE - 0.18
box(b, 0, 0, BAR_Z, 0.34, 0.015, 0.015, 0.8)
for sx in (-1, 1):
    box(b, sx * 0.36, 0, BAR_Z, 0.03, 0.025, 0.03, 1.0, 1)
# The cloth: a grid hanging from the crossbar, gently waved, with a tattered bottom (longer tongues), brighter at the edges.
COLS, ROWS = 10, 12
W, H = 0.62, 1.05
grid = []
for r in range(ROWS + 1):
    row = []
    t = r / ROWS
    for c in range(COLS + 1):
        u = c / COLS
        x = (u - 0.5) * W
        # Tatters: the bottom edge has uneven tongues.
        tongue = 0.18 * (0.5 + 0.5 * math.sin(c * 2.3)) if c % 2 == 0 else 0.0
        z = BAR_Z - 0.02 - t * (H + tongue * t)
        y = 0.05 * math.sin(u * math.pi * 2.0 + t * 2.0) * t
        edge = max(abs(u - 0.5) * 2.0, t ** 3)
        row.append(b.v((x, y, z), 0.45 + 0.5 * edge))
    grid.append(row)
for r in range(ROWS):
    for c in range(COLS):
        # Holes in the cloth near the bottom.
        if r >= ROWS - 3 and (c * 7 + r * 3) % 5 == 0:
            continue
        b.f([grid[r][c], grid[r][c + 1], grid[r + 1][c + 1], grid[r + 1][c]])
b.finish(materials=("Glow", "Gold"))

# --- Blade ---
b = Builder("SM_OrderBlade")
L, HILT = 1.6, 0.22
# Hilt and guard.
box(b, 0, 0, HILT * 0.5, 0.02, 0.025, HILT * 0.5, 0.7)
box(b, 0, 0, HILT, 0.02, 0.14, 0.025, 0.9)
# A curved blade in the YZ plane: a spine and an edge, tapering to the tip, curving toward +Y.
SEG = 14
left, right = [], []
for i in range(SEG + 1):
    t = i / SEG
    z = HILT + t * (L - HILT)
    curve = 0.12 * t * t
    half = 0.07 * (1.0 - t) ** 0.7 + 0.004
    left.append((b.v((0.012, curve - half, z), 0.6 + 0.4 * t), b.v((-0.012, curve - half, z), 0.6 + 0.4 * t)))
    right.append((b.v((0.0, curve + half * 1.25, z), 1.0), None))
for i in range(SEG):
    l0f, l0b = left[i]; l1f, l1b = left[i + 1]
    r0 = right[i][0]; r1 = right[i + 1][0]
    b.f([l0f, l1f, r1, r0])
    b.f([r0, r1, l1b, l0b])
    b.f([l0b, l1b, l1f, l0f])
b.finish()

# --- Chevron ---
b = Builder("SM_OrderChevron")
TH = 0.05
pts = [(-0.25, 0.12), (0.0, -0.12), (0.25, 0.12), (0.17, 0.18), (0.0, 0.02), (-0.17, 0.18)]
front = [b.v((TH, y, z), 1.0) for y, z in pts]
back = [b.v((-TH, y, z), 0.8) for y, z in pts]
# Two quads per side (left arm, right arm) so every face is convex.
for side in (front, back):
    b.f([side[0], side[1], side[4], side[5]])
    b.f([side[1], side[2], side[3], side[4]])
n = len(pts)
for i in range(n):
    j = (i + 1) % n
    b.f([front[i], front[j], back[j], back[i]])
b.finish()

# --- Pillar ---
b = Builder("SM_OrderPillar")
tube(b, 0, 0, 0.0, 1.0, 0.5, sides=24, g0=1.0, g1=0.0, caps=False)
b.finish()

# --- Dot ---
b = Builder("SM_OrderDot")
bm = b.bm
bmesh.ops.create_icosphere(bm, subdivisions=2, radius=0.5)
for vert in bm.verts:
    b.glow[vert] = 1.0
b.finish(smooth=True)
print("ORDER done")
