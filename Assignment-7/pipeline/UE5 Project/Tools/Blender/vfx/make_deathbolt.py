"""Deathbolt projectile mesh and vein texture (designer 2026-11-03, W1-VFX-07: a hard black spike with barbs swept back,
reference Agentic Documentation/images/deathbolt-reference.png). Editor tooling only.
Builds a faceted obsidian spike along +X (tip at x = +5 cm, so the 10 cm collision sphere at the actor origin covers it,
body back to x = -47 cm) with curved barbs hooked backward, flat shaded. Vertex colour R = glow along the length
(1 at the tip, 0 at the back), G = barb (1 at a barb's point). UVs from Smart UV Project for the vein texture.
Writes <out_dir>/SM_Deathbolt.fbx, <out_dir>/T_Deathbolt_Veins.png (greyscale ridged veins) and two preview renders.
usage: blender -b --factory-startup --python-exit-code 1 -P make_deathbolt.py -- <out_dir>"""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
rng = np.random.default_rng(13)
bpy.ops.wm.read_factory_settings(use_empty=True)   # no default cube: it would be exported with the bolt

TIP_X, BACK_X = 0.05, -0.47          # metres (exported as cm: 5 cm and -47 cm)
# body rings: (x, half width Y, half height Z); 6-sided, flattened like a blade
RINGS = [(-0.020, 0.026, 0.018), (-0.070, 0.046, 0.030), (-0.115, 0.028, 0.021), (-0.190, 0.031, 0.024),
         (-0.270, 0.022, 0.018), (-0.350, 0.016, 0.013), (-0.420, 0.009, 0.008)]
SIDES = 6
# barbs: (x on the body, angle around the axis in degrees, length, outward reach, base size)
BARBS = [(-0.050, 0, 0.120, 0.055, 0.036), (-0.050, 180, 0.120, 0.055, 0.036),
         (-0.110, 60, 0.090, 0.040, 0.016), (-0.110, 240, 0.090, 0.040, 0.016),
         (-0.150, 130, 0.075, 0.035, 0.014), (-0.150, 310, 0.075, 0.035, 0.014),
         (-0.200, 10, 0.070, 0.032, 0.013), (-0.200, 190, 0.070, 0.032, 0.013),
         (-0.255, 95, 0.055, 0.026, 0.011), (-0.255, 275, 0.055, 0.026, 0.011),
         (-0.300, 35, 0.045, 0.022, 0.009), (-0.300, 215, 0.045, 0.022, 0.009),
         (-0.350, 150, 0.035, 0.016, 0.007), (-0.350, 330, 0.035, 0.016, 0.007),
         (-0.395, 70, 0.025, 0.012, 0.005), (-0.395, 250, 0.025, 0.012, 0.005)]


def body_radius(x):
    """Interpolated (half width, half height) of the body at x."""
    for (x0, y0, z0), (x1, y1, z1) in zip(RINGS, RINGS[1:]):
        if x1 <= x <= x0:
            t = (x0 - x) / (x0 - x1)
            return y0 + (y1 - y0) * t, z0 + (z1 - z0) * t
    return RINGS[-1][1], RINGS[-1][2]


def radial(theta, ry, rz):
    return Vector((0.0, math.cos(theta) * ry, math.sin(theta) * rz))


bm = bmesh.new()
col = bm.loops.layers.color.new("Col")
glow_of = {}


def vert(p, barb=0.0):
    v = bm.verts.new(p)
    glow_of[v] = (max(0.0, min(1.0, (p.x - BACK_X) / (TIP_X - BACK_X))), barb)
    return v


def face(vs):
    try:
        bm.faces.new(vs)
    except ValueError:
        pass


# --- body: tip point, rings with a little crystal jitter, back point ---
tip = vert(Vector((TIP_X, 0, 0)))
back = vert(Vector((BACK_X, 0, 0)))
rings = []
for i, (x, ry, rz) in enumerate(RINGS):
    ring = []
    for s in range(SIDES):
        th = 2 * math.pi * s / SIDES + (0.25 if i % 2 else 0.0)
        j = 1.0 + rng.uniform(-0.12, 0.12)
        ring.append(vert(Vector((x + rng.uniform(-0.004, 0.004), 0, 0)) + radial(th, ry * j, rz * j)))
    rings.append(ring)
for s in range(SIDES):
    face([tip, rings[0][s], rings[0][(s + 1) % SIDES]])
    face([back, rings[-1][(s + 1) % SIDES], rings[-1][s]])
for a, b in zip(rings, rings[1:]):
    for s in range(SIDES):
        face([a[s], b[s], b[(s + 1) % SIDES], a[(s + 1) % SIDES]])

# --- barbs: triangular horns, base sunk into the body, hooked backward and outward ---
for (x, ang, length, reach, size) in BARBS:
    th = math.radians(ang)
    ry, rz = body_radius(x)
    out = radial(th, 1.0, 1.0).normalized()
    centre = Vector((x, 0, 0)) + radial(th, ry * 0.55, rz * 0.55)
    side = Vector((1, 0, 0)).cross(out).normalized()
    base = [centre + Vector((size * 0.9, 0, 0)), centre + side * size * 0.8 + Vector((-size * 0.6, 0, 0)),
            centre - side * size * 0.8 + Vector((-size * 0.6, 0, 0))]
    mid_c = centre + out * reach * 0.75 + Vector((-length * 0.45, 0, 0))
    mid = [mid_c + (p - centre) * 0.6 for p in base]
    apex_p = centre + out * reach + Vector((-length, 0, 0)) + side * rng.uniform(-0.2, 0.2) * size
    bv = [vert(p, 0.0) for p in base]
    mv = [vert(p, 0.5) for p in mid]
    av = vert(apex_p, 1.0)
    face(list(reversed(bv)))
    for k in range(3):
        n = (k + 1) % 3
        face([bv[k], bv[n], mv[n], mv[k]])
        face([mv[k], mv[n], av])

bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
for f in bm.faces:
    f.smooth = False
    for loop in f.loops:
        g, b = glow_of.get(loop.vert, (0.0, 0.0))
        loop[col] = (g, b, 0.0, 1.0)

me = bpy.data.meshes.new("SM_Deathbolt")
bm.to_mesh(me)
bm.free()
obj = bpy.data.objects.new("SM_Deathbolt", me)
bpy.context.scene.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.02)
bpy.ops.object.mode_set(mode="OBJECT")
print("BOLT verts %d faces %d bounds x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f" % (
    len(me.vertices), len(me.polygons), min(v.co.x for v in me.vertices), max(v.co.x for v in me.vertices),
    min(v.co.y for v in me.vertices), max(v.co.y for v in me.vertices),
    min(v.co.z for v in me.vertices), max(v.co.z for v in me.vertices)))

fbx = os.path.join(out_dir, "SM_Deathbolt.fbx")
bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, mesh_smooth_type="FACE", use_mesh_modifiers=True,
                         axis_forward="-Z", axis_up="Y", apply_unit_scale=True, add_leaf_bones=False,
                         colors_type="LINEAR", bake_space_transform=False)
print("BOLT exported", fbx)

# --- vein texture: ridged noise = thin bright cracks on black ---
N = 512


def value_noise(cells, seed):
    r = np.random.default_rng(seed).random((cells + 1, cells + 1))
    r[-1, :] = r[0, :]; r[:, -1] = r[:, 0]
    t = np.linspace(0, cells, N, endpoint=False)
    i = t.astype(int); f = t - i; f = f * f * (3 - 2 * f)
    a = r[i][:, i]; b = r[i][:, i + 1]; c = r[i + 1][:, i]; d = r[i + 1][:, i + 1]
    top = a + (b - a) * f[None, :]; bot = c + (d - c) * f[None, :]
    return top + (bot - top) * f[:, None]


acc = np.zeros((N, N)); amp = 1.0; tot = 0.0
for o, cells in enumerate((4, 8, 16, 32)):
    n = value_noise(cells, 50 + o)
    ridge = (1.0 - np.abs(2.0 * n - 1.0)) ** 8
    acc += amp * ridge; tot += amp; amp *= 0.55
veins = np.clip((acc / tot - 0.08) / 0.45, 0, 1)
img = bpy.data.images.new("T_Deathbolt_Veins", N, N, alpha=False)
px = np.zeros((N, N, 4), dtype=np.float32)
px[..., 0] = px[..., 1] = px[..., 2] = veins; px[..., 3] = 1.0
img.pixels.foreach_set(px.ravel())
img.filepath_raw = os.path.join(out_dir, "T_Deathbolt_Veins.png"); img.file_format = "PNG"
img.save()
print("BOLT veins mean %.3f" % veins.mean())

# --- preview renders (workbench, vertex colour) to check the silhouette ---
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.color_type = "VERTEX"
if me.color_attributes: me.color_attributes.active_color = me.color_attributes[0]
scene.display.shading.light = "STUDIO"
scene.render.resolution_x, scene.render.resolution_y = 1400, 500
scene.world = bpy.data.worlds.new("w"); scene.world.color = (0.2, 0.2, 0.2)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam); scene.camera = cam
cam.data.type = "ORTHO"; cam.data.ortho_scale = 0.62
for name, loc, rot in (("top", (-0.21, 0, 1.0), (0, 0, 0)), ("side", (-0.21, -1.0, 0), (math.pi / 2, 0, 0)),
                       ("3q", (0.25, -0.55, 0.3), (math.radians(65), 0, math.radians(40)))):
    cam.location = loc; cam.rotation_euler = rot
    cam.data.type = "PERSP" if name == "3q" else "ORTHO"
    scene.render.filepath = os.path.join(out_dir, "preview_%s.png" % name)
    bpy.ops.render.render(write_still=True)
print("BOLT previews written")
