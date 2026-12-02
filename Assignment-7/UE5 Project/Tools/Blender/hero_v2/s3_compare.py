"""Hero v2, step 3 probe: how far the new model is from the old Hero body (same character, older Meshy export) and from
the UE5 Mannequin skeleton (reference armature from an exported Unreal animation). Prints per-joint data.
usage: blender -b --factory-startup --python-exit-code 1 -P s3_compare.py -- <s2.blend> <old_body.fbx> <anim.fbx>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils.bvhtree import BVHTree
import common as C

blend, old_fbx, anim_fbx = C.args()
bpy.ops.wm.open_mainfile(filepath=blend)
new = bpy.data.objects["SKM_Hero"]
dg = bpy.context.evaluated_depsgraph_get()
tree_new = BVHTree.FromObject(new, dg)
old_objs = C.import_fbx(old_fbx)
old_arm = next(o for o in old_objs if o.type == "ARMATURE")
old_mesh = next(o for o in old_objs if o.type == "MESH")
tree_old = BVHTree.FromObject(old_mesh, bpy.context.evaluated_depsgraph_get())
ds = []
mw = new.matrix_world
for i in range(0, len(new.data.vertices), 20):
    p = mw @ new.data.vertices[i].co
    loc, n, idx, d = tree_old.find_nearest(p)
    ds.append(d if d is not None else 9)
ds.sort()
print("S3 new->old surface distance: median %.4f m, 90%% %.4f, 99%% %.4f, max %.4f" % (
    ds[len(ds) // 2], ds[int(len(ds) * 0.9)], ds[int(len(ds) * 0.99)], ds[-1]))
lo, hi = C.bounds([old_mesh])
print("S3 old bounds", tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi))
ref = [o for o in C.import_fbx(anim_fbx) if o.type == "ARMATURE"][0]
for o in list(bpy.data.objects):
    if o.type == "MESH" and o not in (new, old_mesh):
        bpy.data.objects.remove(o)


def inside(tree, p):
    """Point inside the closed mesh: odd number of hits along +X."""
    from mathutils import Vector
    hits, q = 0, p.copy()
    for _ in range(50):
        loc, n, i, d = tree.ray_cast(q, Vector((1, 0, 0)))
        if loc is None:
            break
        hits += 1
        q = loc + Vector((1e-4, 0, 0))
    return hits % 2 == 1


print("S3 ref armature %s scale %s bones %d" % (ref.name, tuple(round(x, 4) for x in ref.matrix_world.to_scale()), len(ref.data.bones)))
for name in ["pelvis", "spine_01", "spine_03", "spine_05", "neck_01", "head", "clavicle_r", "upperarm_r", "lowerarm_r",
             "hand_r", "middle_01_r", "upperarm_l", "lowerarm_l", "hand_l", "thigh_r", "calf_r", "foot_r", "ball_r",
             "thigh_l", "calf_l", "foot_l"]:
    po = old_arm.matrix_world @ old_arm.data.bones[name].head_local
    pr = ref.matrix_world @ ref.data.bones[name].head_local if name in ref.data.bones else None
    print("S3 %-12s old=(%.3f,%.3f,%.3f) in_new=%s ref=(%s)" % (
        name, po.x, po.y, po.z, inside(tree_new, po), ",".join("%.3f" % v for v in pr) if pr else "-"))
