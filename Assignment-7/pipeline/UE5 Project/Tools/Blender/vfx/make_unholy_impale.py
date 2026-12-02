"""Unholy Impale spear mesh (designer 2026-11-08, reference image: a long dark spear with a leaf blade, a clawed guard,
a thin shaft and a crescent butt). Editor tooling only.
Builds the spear along +X, tip at +LENGTH/2, pivot exactly at mid-length: the projectile's collision sphere sits on the
pivot, so the spear scales around the point where it is stuck. Flat shaded.
Vertex colour R = glow along the length (1 at the tip, 0 at the butt), G = claws and guard core (same channels as
M_Deathbolt, whose veins texture it reuses). UVs from Smart UV Project.
Writes <out_dir>/SM_UnholyImpale.fbx and preview renders.
usage: blender -b --factory-startup --python-exit-code 1 -P make_unholy_impale.py -- <out_dir>"""
import bpy, bmesh, sys, os, math
from mathutils import Vector

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

LENGTH = 2.4        # metres (exported as cm)
SIDES = 8


def x_at(s):
    """s = 0 at the tip, 1 at the butt."""
    return LENGTH * (0.5 - s)


# body rings: (s, half width Y, half thickness Z, section power: 1 = diamond, 2 = round, glow of the guard core)
RINGS = [(0.020, 0.010, 0.0035, 1.0, 0.0), (0.100, 0.050, 0.0100, 1.0, 0.0), (0.160, 0.075, 0.0140, 1.0, 0.1),
         (0.195, 0.088, 0.0160, 1.0, 0.2), (0.210, 0.034, 0.0190, 1.2, 0.2), (0.235, 0.024, 0.0190, 1.4, 0.2),
         (0.265, 0.048, 0.0280, 1.2, 0.7), (0.297, 0.074, 0.0400, 1.1, 1.0), (0.325, 0.058, 0.0340, 1.2, 0.7),
         (0.355, 0.026, 0.0220, 1.6, 0.2), (0.400, 0.0165, 0.0160, 2.0, 0.0), (0.450, 0.0125, 0.0125, 2.0, 0.0),
         (0.600, 0.0115, 0.0115, 2.0, 0.0), (0.700, 0.0120, 0.0120, 2.0, 0.0), (0.790, 0.0130, 0.0130, 2.0, 0.0),
         (0.830, 0.0360, 0.0210, 1.3, 0.5), (0.855, 0.0520, 0.0250, 1.1, 0.8), (0.885, 0.0290, 0.0180, 1.3, 0.3),
         (0.920, 0.0340, 0.0115, 1.0, 0.1), (0.965, 0.0180, 0.0070, 1.0, 0.0)]

# claws: (axis angle in degrees, (s, reach) of the base, of the control point and of the point, base half width)
# Angle 0 = +Y, the flat plane of the blade; every claw is built on both sides of the spear.
CLAWS = [(0, (0.165, 0.046), (0.215, 0.135), (0.262, 0.142), 0.030),   # blade barbs, swept back
         (0, (0.240, 0.026), (0.246, 0.078), (0.212, 0.082), 0.012),   # small hooks on the neck, toward the tip
         (0, (0.292, 0.060), (0.284, 0.135), (0.252, 0.165), 0.024),   # guard, toward the tip
         (0, (0.312, 0.052), (0.330, 0.150), (0.382, 0.172), 0.026),   # guard, toward the butt
         (90, (0.290, 0.030), (0.285, 0.085), (0.258, 0.108), 0.018),  # guard seen from behind: a cross
         (90, (0.312, 0.028), (0.330, 0.090), (0.372, 0.112), 0.018),
         (0, (0.372, 0.016), (0.392, 0.056), (0.436, 0.064), 0.009),   # thorns where the shaft starts
         (90, (0.400, 0.012), (0.420, 0.044), (0.462, 0.052), 0.007),
         # designer 2026-11-08: the 4 butt claws in the blade plane (2 toward the tip, 2 toward the butt) are removed.
         (90, (0.850, 0.018), (0.838, 0.056), (0.808, 0.066), 0.010)]

bm = bmesh.new()
col = bm.loops.layers.color.new("Col")
glow_of = {}


def vert(p, barb=0.0):
    v = bm.verts.new(p)
    r = max(0.0, min(1.0, (p.x + LENGTH / 2) / LENGTH))
    glow_of[v] = (r, barb)
    return v


def face(vs):
    try:
        bm.faces.new(vs)
    except ValueError:
        pass


def section_radius(theta, ry, rz, power):
    c, s = abs(math.cos(theta)) / ry, abs(math.sin(theta)) / rz
    return (c ** power + s ** power) ** (-1.0 / power)


# --- body ---
tip = vert(Vector((x_at(0.0), 0, 0)))
butt = vert(Vector((x_at(1.0), 0, 0)))
rings = []
for (s, ry, rz, power, core) in RINGS:
    ring = []
    for k in range(SIDES):
        th = 2 * math.pi * k / SIDES
        r = section_radius(th, ry, rz, power)
        ring.append(vert(Vector((x_at(s), math.cos(th) * r, math.sin(th) * r)), core))
    rings.append(ring)
for k in range(SIDES):
    n = (k + 1) % SIDES
    face([tip, rings[0][k], rings[0][n]])
    face([butt, rings[-1][n], rings[-1][k]])
for a, b in zip(rings, rings[1:]):
    for k in range(SIDES):
        n = (k + 1) % SIDES
        face([a[k], b[k], b[n], a[n]])


# --- claws: flat curved thorns, the base sunk into the body ---
def claw(out, base, ctrl, point, width):
    x_axis = Vector((1, 0, 0))
    normal = x_axis.cross(out).normalized()
    p0, p1, p2 = [Vector((x_at(s), 0, 0)) + out * reach for (s, reach) in (base, ctrl, point)]
    stations = 5
    sections = []
    for i in range(stations):
        t = i / stations
        c = p0 * (1 - t) ** 2 + p1 * 2 * t * (1 - t) + p2 * t ** 2
        tangent = ((p1 - p0) * 2 * (1 - t) + (p2 - p1) * 2 * t).normalized()
        side = tangent.cross(normal).normalized()
        w = width * (1 - t) ** 0.8
        th = max(width * 0.32, 0.004) * (1 - t) ** 0.8
        g = 0.25 + 0.75 * t
        sections.append([vert(c + side * w, g), vert(c + normal * th, g), vert(c - side * w, g), vert(c - normal * th, g)])
    apex = vert(p2, 1.0)
    face(list(reversed(sections[0])))
    for a, b in zip(sections, sections[1:]):
        for k in range(4):
            n = (k + 1) % 4
            face([a[k], b[k], b[n], a[n]])
    for k in range(4):
        face([sections[-1][k], apex, sections[-1][(k + 1) % 4]])


for (angle, base, ctrl, point, width) in CLAWS:
    th = math.radians(angle)
    out = Vector((0, math.cos(th), math.sin(th)))
    claw(out, base, ctrl, point, width)
    claw(-out, base, ctrl, point, width)

bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
for f in bm.faces:
    f.smooth = False
    for loop in f.loops:
        g, b = glow_of.get(loop.vert, (0.0, 0.0))
        loop[col] = (g, b, 0.0, 1.0)

me = bpy.data.meshes.new("SM_UnholyImpale")
bm.to_mesh(me)
bm.free()
obj = bpy.data.objects.new("SM_UnholyImpale", me)
bpy.context.scene.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
bpy.ops.object.mode_set(mode="OBJECT")
print("SPEAR verts %d faces %d bounds x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f" % (
    len(me.vertices), len(me.polygons), min(v.co.x for v in me.vertices), max(v.co.x for v in me.vertices),
    min(v.co.y for v in me.vertices), max(v.co.y for v in me.vertices),
    min(v.co.z for v in me.vertices), max(v.co.z for v in me.vertices)))

fbx = os.path.join(out_dir, "SM_UnholyImpale.fbx")
bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, mesh_smooth_type="FACE", use_mesh_modifiers=True,
                         axis_forward="-Z", axis_up="Y", apply_unit_scale=True, add_leaf_bones=False,
                         colors_type="LINEAR", bake_space_transform=False)
print("SPEAR exported", fbx)

# --- preview renders (workbench, vertex colour) to check the silhouette ---
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.color_type = "VERTEX"
if me.color_attributes:
    me.color_attributes.active_color = me.color_attributes[0]
scene.display.shading.light = "STUDIO"
scene.render.resolution_x, scene.render.resolution_y = 1800, 420
scene.world = bpy.data.worlds.new("w")
scene.world.color = (0.2, 0.2, 0.2)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.type = "ORTHO"
cam.data.ortho_scale = 2.6
for name, loc, rot in (("top", (0, 0, 3.0), (0, 0, 0)), ("side", (0, -3.0, 0), (math.pi / 2, 0, 0))):
    cam.location = loc
    cam.rotation_euler = rot
    scene.render.filepath = os.path.join(out_dir, "preview_%s.png" % name)
    bpy.ops.render.render(write_still=True)
print("SPEAR previews written")
