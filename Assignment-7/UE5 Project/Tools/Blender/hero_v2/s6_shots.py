"""Hero v2, step 6: review shots of the rigged body, at rest or posed by an Unreal animation (bone rotations only, the
rig's rest orientations are Manny's so the clip applies as is), with the Manny reference skeleton drawn next to it.
usage: blender -b --factory-startup --python-exit-code 1 -P s6_shots.py -- <rig.blend> <out_dir> <tag> [<anim.fbx> <frame>]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
import common as C

a = C.args()
blend, out, tag = a[0], a[1], a[2]
anim, frame = (a[3], int(a[4])) if len(a) > 4 else (None, 0)
bpy.ops.wm.open_mainfile(filepath=blend)
mesh = bpy.data.objects["SKM_Hero"]
rig = bpy.data.objects["root"]
for o in list(bpy.data.objects):
    if o.name.startswith("REF_"):
        bpy.data.objects.remove(o)
if anim:
    new = C.import_fbx(anim)
    src = next(o for o in new if o.type == "ARMATURE")
    for o in new:
        if o is not src:
            bpy.data.objects.remove(o)
    bpy.context.scene.frame_set(frame)
    bpy.context.view_layer.update()
    # local rotations copied bone by bone (same rest orientations); translations ignored except for nothing
    for pb in rig.pose.bones:
        sp = src.pose.bones.get(pb.name)
        if sp:
            pb.rotation_mode = "QUATERNION"
            sp_rot = sp.matrix_basis.to_quaternion() if sp.rotation_mode != "QUATERNION" else sp.rotation_quaternion
            pb.rotation_quaternion = sp.matrix_basis.to_quaternion()
    bpy.context.view_layer.update()
    src.hide_render = True
mesh.data.materials.clear()
mesh.data.materials.append(C.textured_material())
cam = C.setup_camera(800)
lo, hi = C.bounds([mesh])
for yaw, t in ((0, "front"), (90, "left"), (180, "back"), (270, "right")):
    C.shoot(cam, [mesh], os.path.join(out, "%s_%s.png" % (tag, t)), yaw)
H = hi.z - lo.z
for s in ("r", "l"):
    h = rig.matrix_world @ rig.pose.bones["hand_" + s].head
    m = rig.matrix_world @ rig.pose.bones["middle_02_" + s].head
    C.shoot(cam, [mesh], os.path.join(out, "%s_hand_%s.png" % (tag, s)), 0 if s == "r" else 0, center=h.lerp(m, 0.5), size=0.3)
    C.shoot(cam, [mesh], os.path.join(out, "%s_hand_%s_side.png" % (tag, s)), 270 if s == "r" else 90, center=h.lerp(m, 0.5), size=0.3)
    sh = rig.matrix_world @ rig.pose.bones["upperarm_" + s].head
    C.shoot(cam, [mesh], os.path.join(out, "%s_shoulder_%s.png" % (tag, s)), 330 if s == "r" else 30, center=sh, size=0.45)
print("S6 shots", tag)
