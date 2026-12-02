"""Re-skins the Hero's cloak (designer, W1-ANIM-50): cloak vertices stop following the arm and leg bones.
  - cloak = texture colour (olive cloth) + neighbourhood vote (hero_cloak_lib.cloth_mask)
  - on the cloak, arm/hand weights go to the clavicle of that side, leg weights go to the pelvis
  - a band of a few edge rings around the cloak blends original and new weights (no tear at the seam), then smoothing
  - renders before/after in a "fall" test pose (arms up, legs apart) and exports the fixed FBX
usage: blender -b --factory-startup --python hero_cloak_fix.py -- <in.fbx> <basecolor.png> <out.fbx> <render_dir>"""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
import hero_cloak_lib as L

args = sys.argv[sys.argv.index("--") + 1:]
src, tex, dst, out = args
P = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3,
         band_rings=4, smooth_iterations=6)

ARM_PREFIXES = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
LEG_PREFIXES = ("thigh", "calf", "foot", "ball")


def remap_target(name):
    side = "_l" if name.endswith("_l") else "_r" if name.endswith("_r") else ""
    if name.startswith(ARM_PREFIXES) and side:
        return "clavicle" + side
    if name.startswith(LEG_PREFIXES):
        return "pelvis"
    return name


def read_weights(mesh):
    names = {g.index: g.name for g in mesh.vertex_groups}
    return [{names[e.group]: e.weight for e in v.groups if e.weight > 0.0} for v in mesh.data.vertices]


def write_weights(mesh, weights):
    groups = {g.name: g for g in mesh.vertex_groups}
    for g in mesh.vertex_groups:
        g.remove(list(range(len(mesh.data.vertices))))
    for i, w in enumerate(weights):
        for n, x in w.items():
            if x > 1e-4:
                if n not in groups:
                    groups[n] = mesh.vertex_groups.new(name=n)
                groups[n].add([i], x, "REPLACE")


def normalize(w, max_influences=8):
    items = sorted(w.items(), key=lambda kv: -kv[1])[:max_influences]
    s = sum(x for _, x in items)
    return {n: x / s for n, x in items} if s > 0 else w


def pose_fall(arm):
    """Arms raised sideways, legs apart, knees bent: the poses where the old weights tore the cloak."""
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="POSE")

    def rot(bone, axis, deg):
        pb = arm.pose.bones.get(bone)
        if not pb:
            return
        head = pb.head.copy()
        R = Matrix.Translation(head) @ Matrix.Rotation(math.radians(deg), 4, axis) @ Matrix.Translation(-head)
        pb.matrix = R @ pb.matrix
        bpy.context.view_layer.update()

    rot("upperarm_l", "Y", -75); rot("upperarm_r", "Y", 75)
    rot("lowerarm_l", "X", -40); rot("lowerarm_r", "X", -40)
    rot("thigh_l", "Y", 20); rot("thigh_r", "Y", -20)
    rot("thigh_l", "X", -35); rot("calf_l", "X", 60)
    bpy.ops.object.mode_set(mode="OBJECT")


arm, mesh = L.load_fbx(src)
cols = L.vertex_colors_from_texture(mesh, tex)
nb = L.neighbours(mesh)
mask, score = L.cloth_mask(cols, nb, P)

old = read_weights(mesh)
remapped = []
for w in old:
    r = {}
    for n, x in w.items():
        t = remap_target(n)
        r[t] = r.get(t, 0.0) + x
    remapped.append(r)

# blend factor: 1 on the cloak, a ramp over a few edge rings around it, 0 elsewhere (arms and legs keep theirs)
ring = [0 if m else -1 for m in mask]
frontier = [i for i, m in enumerate(mask) if m]
for r in range(1, P["band_rings"] + 1):
    nxt = []
    for i in frontier:
        for j in nb[i]:
            if ring[j] < 0:
                ring[j] = r; nxt.append(j)
    frontier = nxt
f = [0.0 if r < 0 else 1.0 - r / (P["band_rings"] + 1.0) for r in ring]
new = []
for i, w in enumerate(old):
    if f[i] <= 0.0:
        new.append(w); continue
    m = {}
    for n in set(w) | set(remapped[i]):
        m[n] = (1.0 - f[i]) * w.get(n, 0.0) + f[i] * remapped[i].get(n, 0.0)
    new.append(m)

# smooth the new weights inside the band + cloak (each influence averaged with the neighbours)
active = [i for i in range(len(new)) if f[i] > 0.0]
for _ in range(P["smooth_iterations"]):
    nxt = {}
    for i in active:
        acc = dict(new[i]); cnt = 1
        for j in nb[i]:
            for n, x in new[j].items():
                acc[n] = acc.get(n, 0.0) + x
            cnt += 1
        nxt[i] = {n: x / cnt for n, x in acc.items()}
    for i, w in nxt.items():
        new[i] = w
new = [normalize(w) if f[i] > 0.0 else w for i, w in enumerate(new)]

moved = sum(1 for i in active if any(n.startswith(ARM_PREFIXES + LEG_PREFIXES) for n in old[i]))
print("FIX cloak=%d band+cloak=%d had_limb_weights=%d" % (sum(mask), len(active), moved))

# before/after renders in the test pose, coloured by texture
L.set_point_colors(mesh, cols, "tex")
cam = L.setup_render(700)
pose_fall(arm)
for yaw, tag in ((0, "front"), (180, "back"), (90, "side")):
    L.render_view(cam, mesh, os.path.join(out, "before_%s.png" % tag), yaw)
write_weights(mesh, new)
for yaw, tag in ((0, "front"), (180, "back"), (90, "side")):
    L.render_view(cam, mesh, os.path.join(out, "after_%s.png" % tag), yaw)

# back to the rest pose, export
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")
for pb in arm.pose.bones:
    pb.matrix_basis = Matrix()
bpy.ops.object.mode_set(mode="OBJECT")
mesh.data.color_attributes.remove(mesh.data.color_attributes["tex"])
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True); mesh.select_set(True)
bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                         bake_anim=False, mesh_smooth_type="FACE", path_mode="AUTO")
print("EXPORTED", dst)
