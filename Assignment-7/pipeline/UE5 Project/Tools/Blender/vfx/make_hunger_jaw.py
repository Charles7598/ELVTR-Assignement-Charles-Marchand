"""Hunger jaw v2 (designer, 2026-11-14: "more detailed and stylish in 3D"): the upper half of a spectral bite.
The lower half is the same mesh turned upside down by the game. Editor tooling only.
- A sculpted arc in the XZ plane (X right, Z up) centred on the origin, opening downward; its ends wrap back along -Y,
  around the prey (the hero stands toward +Y).
- A crest of hooked spikes along its outer edge, swept back.
- Curved, tapering fangs along its inner edge pointing at the centre: two big canines, a row of incisors between them,
  smaller side teeth, and a second row of short teeth behind.
Smooth shaded. Vertex colour R = glow (1 at the fang and spike tips, low on the arc), so the points burn brighter.
Writes <out_dir>/SM_HungerJaw.fbx and preview renders.
usage: blender -b --factory-startup --python-exit-code 1 -P make_hunger_jaw.py -- <out_dir>"""
import bpy, bmesh, sys, os, math
from mathutils import Vector

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

RADIUS = 0.82          # metres, to the middle of the arc
ARC = (14.0, 166.0)    # degrees, 90 = straight up
WRAP = 0.34            # how far the ends curl back (-Y)
SEGMENTS = 48
SIDES = 10

bm = bmesh.new()
col = bm.loops.layers.color.new("Col")
glow_of = {}


def vert(p, g):
    v = bm.verts.new(p)
    glow_of[v] = g
    return v


def face(vs):
    try:
        bm.faces.new(vs)
    except ValueError:
        pass


def arc_point(t, r=RADIUS):
    """Point on the arc at t in [0,1], radius r; and its outward (radial) and along vectors."""
    a = math.radians(ARC[0] + (ARC[1] - ARC[0]) * t)
    end = abs(math.cos(a))
    p = Vector((math.cos(a) * r, -WRAP * end ** 1.6, math.sin(a) * r))
    out = Vector((math.cos(a), 0.0, math.sin(a)))
    along = Vector((-math.sin(a), 0.0, math.cos(a)))
    return p, out, along


def tube(points, radii, sides, glows, flat=1.0):
    """A tapering tube through points (list of (pos, side_dir, up_dir)), closed at the start, pointed at the end."""
    rings = []
    for (p, side, up), r, g in zip(points, radii, glows):
        ring = []
        for k in range(sides):
            th = 2 * math.pi * k / sides
            ring.append(vert(p + side * math.cos(th) * r + up * math.sin(th) * r * flat, g))
        rings.append(ring)
    for a, b in zip(rings, rings[1:]):
        for k in range(sides):
            n = (k + 1) % sides
            face([a[k], b[k], b[n], a[n]])
    face(list(reversed(rings[0])))
    return rings


# --- the arc: thick in the middle, tapering and curling at both ends ---
points, radii, glows = [], [], []
for i in range(SEGMENTS + 1):
    t = i / SEGMENTS
    p, out, along = arc_point(t)
    taper = math.sin(math.pi * t) ** 0.55
    points.append((p, out, Vector((0, 1, 0))))
    radii.append(0.022 + 0.05 * taper)
    glows.append(0.18 + 0.12 * taper)
rings = tube(points, radii, SIDES, glows, flat=0.75)
face(rings[-1])

# --- the crest: hooked spikes along the outer edge, swept back and out ---
CREST = 13
for c in range(CREST):
    t = 0.08 + 0.84 * c / (CREST - 1)
    p, out, along = arc_point(t)
    taper = math.sin(math.pi * t) ** 0.55
    base_r = 0.022 + 0.05 * taper
    length = 0.07 + 0.11 * taper * (0.7 + 0.3 * ((c * 37) % 5) / 4.0)
    start = p + out * base_r * 0.6
    ctrl = start + out * length * 0.6 + Vector((0, -length * 0.35, 0))
    tip = start + out * length + Vector((0, -length * 0.8, 0)) + along * length * 0.15 * (1 if t > 0.5 else -1)
    pts, rr, gg = [], [], []
    for s in range(5):
        u = s / 4.0
        q = start * (1 - u) ** 2 + ctrl * 2 * u * (1 - u) + tip * u ** 2
        pts.append((q, along, Vector((0, 1, 0))))
        rr.append(0.028 * taper * (1 - u) + 0.002)
        gg.append(0.25 + 0.5 * u)
    tube(pts, rr, 4, gg)
    tip_v = vert(tip + (tip - start).normalized() * 0.02, 0.8)

# --- the fangs: curved, tapering, pointing at the centre ---
def fang(t, length, width, depth_offset=0.0, hook=0.12):
    p, out, along = arc_point(t)
    inward = -out
    start = p + inward * 0.03 + Vector((0, depth_offset, 0))
    # Curve: out of the gum, then hooking slightly toward the middle of the jaw and toward the prey (-Y).
    side = 1.0 if t < 0.5 else -1.0
    ctrl = start + inward * length * 0.55 + along * side * length * hook * 0.5
    tip = start + inward * length + along * side * length * hook + Vector((0, -length * 0.18, 0))
    pts, rr, gg = [], [], []
    steps = 6
    for s in range(steps + 1):
        u = s / steps
        q = start * (1 - u) ** 2 + ctrl * 2 * u * (1 - u) + tip * u ** 2
        pts.append((q, along, Vector((0, 1, 0))))
        rr.append(1.25 * width * (1 - u) ** 1.2 + 0.0015)
        gg.append(0.35 + 0.65 * u ** 1.5)
    tube(pts, rr, 7, gg, flat=0.8)


# Front row: (position along the arc, length, base width).
FRONT = [(0.10, 0.14, 0.022), (0.18, 0.20, 0.028), (0.27, 0.40, 0.045),   # side teeth, left canine
         (0.36, 0.22, 0.030), (0.43, 0.26, 0.032), (0.50, 0.28, 0.034), (0.57, 0.26, 0.032), (0.64, 0.22, 0.030),
         (0.73, 0.40, 0.045), (0.82, 0.20, 0.028), (0.90, 0.14, 0.022)]  # right canine, side teeth
for (t, length, width) in FRONT:
    fang(t, length, width)
# Back row: short teeth between the front ones, set back toward the prey.
for k in range(len(FRONT) - 1):
    t = (FRONT[k][0] + FRONT[k + 1][0]) * 0.5
    fang(t, 0.12, 0.018, depth_offset=-0.045, hook=0.05)

bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
for fc in bm.faces:
    fc.smooth = True
    for loop in fc.loops:
        g = glow_of.get(loop.vert, 0.2)
        loop[col] = (g, 0.0, 0.0, 1.0)

me = bpy.data.meshes.new("SM_HungerJaw")
bm.to_mesh(me)
bm.free()
obj = bpy.data.objects.new("SM_HungerJaw", me)
bpy.context.scene.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
bpy.ops.object.mode_set(mode="OBJECT")
xs = [v.co.x for v in me.vertices]; ys = [v.co.y for v in me.vertices]; zs = [v.co.z for v in me.vertices]
print("JAW verts %d faces %d x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f" % (len(me.vertices), len(me.polygons), min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)))

fbx = os.path.join(out_dir, "SM_HungerJaw.fbx")
bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, mesh_smooth_type="FACE", use_mesh_modifiers=True,
                         axis_forward="-Z", axis_up="Y", apply_unit_scale=True, add_leaf_bones=False,
                         colors_type="LINEAR", bake_space_transform=False)
print("JAW exported", fbx)

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.color_type = "VERTEX"
if me.color_attributes:
    me.color_attributes.active_color = me.color_attributes[0]
scene.display.shading.light = "STUDIO"
scene.render.resolution_x, scene.render.resolution_y = 900, 640
scene.world = bpy.data.worlds.new("w")
scene.world.color = (0.12, 0.12, 0.12)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
for name, loc, rot, ortho in (("front", (0, 3.0, 0.45), (math.pi / 2, 0, math.pi), True),
                              ("3q", (1.9, 2.2, 1.4), (math.radians(68), 0, math.radians(139)), False)):
    cam.data.type = "ORTHO" if ortho else "PERSP"
    cam.data.ortho_scale = 2.3
    cam.location = loc
    cam.rotation_euler = rot
    scene.render.filepath = os.path.join(out_dir, "preview_jaw_%s.png" % name)
    bpy.ops.render.render(write_still=True)
print("JAW previews written")
