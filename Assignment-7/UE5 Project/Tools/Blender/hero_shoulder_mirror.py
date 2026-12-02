"""Replaces the Hero's right-shoulder cloak with a mirror copy of the left one (designer, 2026-11-02: "make the right
shoulder like the left one", no cyan magic on that cloth). Editor tooling only.
  - cloak faces (texture classification, same settings as hero_cloak_cloth.py) on the right shoulder (further than
    R_KEEP from the neck) are deleted
  - the same faces on the left are duplicated, mirrored on X, their bone weights swapped _l <-> _r; same UVs, so the
    copy has the left cloak's texture. The left body shoulder under the cloak is copied too (the right one went with
    the cursed arm), and the shoulder part of the copy gets back faces
  - the hood (above HOOD_HEIGHT) and the folds around the neck are not touched
usage: blender -b --factory-startup --python hero_shoulder_mirror.py -- <body.fbx> <basecolor.png> <out.fbx>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import hero_cloak_lib as L

src, tex, dst = sys.argv[sys.argv.index("--") + 1:]
P = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3)
NECK_BONE = "neck_01"
R_KEEP = 0.22       # m from the neck's axis: the right cloak beyond this goes, the left cloak beyond this is copied
OVERLAP = 0.03      # m: the copy reaches a little further in, so it covers the cut
LOOSE_FACES = 400   # pieces of the old right cloak left loose by the cut, smaller than this, are deleted
HOOD_HEIGHT = 0.84  # fraction of the body height: faces above it (hood) stay as they are
BACK_FROM = 0.68    # fraction of the body height: copy faces above it also get a back face. The right side has no
                    # body shoulder under the cloak (it went with the cursed arm), so the one-sided cloth showed holes
                    # from below. The hanging strips (cloth) stay one-sided.
BACK_OFFSET = 0.002 # m the back face is pushed inside, to avoid flicker
BODY_SHOULDER_X = 0.15     # m: body (non-cloak) faces beyond this on the left, ...
BODY_SHOULDER_FROM = 0.70  # ... and above this fraction of the height, are copied to the right too
ARM_BONES = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")  # the left arm, never copied

arm, mesh = L.load_fbx(src)
me = mesh.data
cols = L.vertex_colors_from_texture(mesh, tex)
nb = L.neighbours(mesh)
mask, _ = L.cloth_mask(cols, nb, P)
mw = mesh.matrix_world
pos = [mw @ v.co for v in me.vertices]
zs = [p.z for p in pos]; zmin, zmax = min(zs), max(zs)
hood_z = zmin + HOOD_HEIGHT * (zmax - zmin)


def centre(f):
    ps = [pos[i] for i in f.vertices]
    return sum((p for p in ps[1:]), ps[0].copy()) / len(ps)


# any cloak corner counts: faces on the edge of the classification were left out and made holes
cloak = [any(mask[i] for i in f.vertices) for f in me.polygons]
cs = [centre(f) for f in me.polygons]
# distance from the neck's vertical axis: the folds around the neck stay as modelled (cutting them left a hole
# behind the neck, PIE 2026-11-02), only the shoulder beyond R_KEEP is replaced
neck = arm.matrix_world @ arm.data.bones[NECK_BONE].head_local


def radius(c):
    return ((c.x - neck.x) ** 2 + (c.y - neck.y) ** 2) ** 0.5


right = [cloak[k] and cs[k].x < 0 and radius(cs[k]) > R_KEEP and cs[k].z < hood_z for k in range(len(cs))]
left = [cloak[k] and cs[k].x > 0 and radius(cs[k]) > R_KEEP - OVERLAP and cs[k].z < hood_z for k in range(len(cs))]
# small pieces of the old right cloak cut loose by the deletion would float: delete them too
deleted_verts = set(i for k, f in enumerate(me.polygons) if right[k] for i in f.vertices)
vert_faces = {}
for k, f in enumerate(me.polygons):
    if not right[k]:
        for i in f.vertices:
            vert_faces.setdefault(i, []).append(k)
seen = set(); loose = 0
for k0, f0 in enumerate(me.polygons):
    if right[k0] or k0 in seen or not cloak[k0] or cs[k0].x >= 0:
        continue
    part, stack = [], [k0]; seen.add(k0)
    while stack:
        k = stack.pop(); part.append(k)
        for i in me.polygons[k].vertices:
            for n in vert_faces.get(i, ()):
                if n not in seen:
                    seen.add(n); stack.append(n)
    small = len(part) < LOOSE_FACES and all(cloak[k] and cs[k].x < 0 for k in part)
    cut = any(i in deleted_verts for k in part for i in me.polygons[k].vertices)
    if small and cut:
        for k in part:
            right[k] = True
        loose += len(part)
print("SHOULDER loose pieces removed: %d faces" % loose)

# the body's right shoulder went with the cursed arm when it was cut out, so the cloak's gaps showed the sky (PIE,
# 2026-11-02): the left one (leather under the cloak) is copied too, never the left arm itself
groups = {g.index: g.name for g in mesh.vertex_groups}


def arm_bone(f):
    best = {}
    for i in f.vertices:
        for g in me.vertices[i].groups:
            best[g.group] = best.get(g.group, 0.0) + g.weight
    name = groups.get(max(best, key=best.get), "") if best else ""
    return name.startswith(ARM_BONES)


body_z = zmin + BODY_SHOULDER_FROM * (zmax - zmin)
shoulder = [not cloak[k] and cs[k].x > BODY_SHOULDER_X and body_z < cs[k].z < hood_z and not arm_bone(f)
            for k, f in enumerate(me.polygons)]
left = [a or b for a, b in zip(left, shoulder)]
print("SHOULDER right faces=%d left faces=%d (body shoulder %d) neck=(%.3f, %.3f)" % (
    sum(right), sum(left), sum(shoulder), neck.x, neck.y))

# copy of the left cloak, as its own object
bpy.context.view_layer.objects.active = mesh
mesh.select_set(True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_mode(type="FACE"); bpy.ops.mesh.select_all(action="DESELECT")
bpy.ops.object.mode_set(mode="OBJECT")
for k, f in enumerate(me.polygons):
    f.select = left[k]
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.duplicate()
bpy.ops.mesh.separate(type="SELECTED")
bpy.ops.object.mode_set(mode="OBJECT")
copy = next(o for o in bpy.data.objects if o.type == "MESH" and o is not mesh)

# delete the right cloak on the body (face indices unchanged: separate only removed the duplicates)
bpy.ops.object.select_all(action="DESELECT")
bpy.context.view_layer.objects.active = mesh; mesh.select_set(True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="DESELECT"); bpy.ops.object.mode_set(mode="OBJECT")
for k, f in enumerate(me.polygons):
    f.select = right[k]
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.delete(type="FACE"); bpy.ops.object.mode_set(mode="OBJECT")

# mirror the copy on X (in world space, the body's middle is x = 0), flip its normals, swap left/right weights
inv = copy.matrix_world.inverted()
for v in copy.data.vertices:
    w = copy.matrix_world @ v.co
    w.x = -w.x
    v.co = inv @ w
bpy.ops.object.select_all(action="DESELECT")
bpy.context.view_layer.objects.active = copy; copy.select_set(True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.mesh.flip_normals()
bpy.ops.object.mode_set(mode="OBJECT")
for g in copy.vertex_groups:
    if g.name.endswith("_l"):
        g.name = g.name[:-2] + "_TMP"
for g in copy.vertex_groups:
    if g.name.endswith("_r"):
        g.name = g.name[:-2] + "_l"
for g in copy.vertex_groups:
    if g.name.endswith("_TMP"):
        g.name = g.name[:-4] + "_r"

# small pieces of the copy cut loose from the rest of it would float: drop them
cnb = L.neighbours(copy)
cpart = [-1] * len(copy.data.vertices); csizes = []
for s in range(len(cpart)):
    if cpart[s] >= 0:
        continue
    cpart[s] = len(csizes); stack = [s]; count = 0
    while stack:
        i = stack.pop(); count += 1
        for j in cnb[i]:
            if cpart[j] < 0:
                cpart[j] = len(csizes); stack.append(j)
    csizes.append(count)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_mode(type="VERT"); bpy.ops.mesh.select_all(action="DESELECT")
bpy.ops.object.mode_set(mode="OBJECT")
for v in copy.data.vertices:
    v.select = csizes[cpart[v.index]] < LOOSE_FACES
dropped = sum(v.select for v in copy.data.vertices)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.delete(type="VERT"); bpy.ops.mesh.select_mode(type="FACE")
bpy.ops.object.mode_set(mode="OBJECT")
print("SHOULDER loose copy vertices dropped: %d" % dropped)

# back faces on the shoulder part of the copy (see BACK_FROM)
back_z = zmin + BACK_FROM * (zmax - zmin)
cm = copy.matrix_world
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="DESELECT"); bpy.ops.object.mode_set(mode="OBJECT")
backs = 0
for f in copy.data.polygons:
    f.select = (cm @ f.center).z > back_z
    backs += f.select
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.duplicate()
bpy.ops.mesh.flip_normals()
bpy.ops.object.mode_set(mode="OBJECT")
copy.data.update()
for v in copy.data.vertices:
    if v.select:  # the duplicate, normals already flipped: they point under the cloak
        v.co += v.normal * BACK_OFFSET / max(1e-6, cm.to_scale()[0])
print("SHOULDER back faces=%d" % backs)

bpy.ops.object.select_all(action="DESELECT")
copy.select_set(True); mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.object.join()
print("SHOULDER verts=%d" % len(mesh.data.vertices))

bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True); mesh.select_set(True)
bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                         bake_anim=False, mesh_smooth_type="FACE", path_mode="AUTO")
print("EXPORTED", dst)
