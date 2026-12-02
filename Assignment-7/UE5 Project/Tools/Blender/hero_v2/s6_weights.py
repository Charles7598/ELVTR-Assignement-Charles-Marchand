"""Hero v2: weight review. Colours each vertex by its dominant bone family (thumb red, index orange, middle yellow,
ring green, pinky blue, hand white, forearm grey, upper arm purple, twist bones cyan) and shoots the hands and arms.
usage: blender -b --factory-startup --python-exit-code 1 -P s6_weights.py -- <rig.blend> <out_dir> <tag> [<anim.fbx> <frame>]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import common as C

a = C.args()
blend, out, tag = a[0], a[1], a[2]
bpy.ops.wm.open_mainfile(filepath=blend)
mesh = bpy.data.objects["SKM_Hero"]
rig = bpy.data.objects["root"]
if len(a) > 4:
    new = C.import_fbx(a[3])
    src = next(o for o in new if o.type == "ARMATURE")
    bpy.context.scene.frame_set(int(a[4]))
    bpy.context.view_layer.update()
    for pb in rig.pose.bones:
        sp = src.pose.bones.get(pb.name)
        if sp:
            pb.rotation_mode = "QUATERNION"
            pb.rotation_quaternion = sp.matrix_basis.to_quaternion()
    for o in new:
        o.hide_render = True
COL = [("thumb", (1, 0.1, 0.1)), ("index", (1, 0.55, 0)), ("middle", (1, 1, 0.1)), ("ring", (0.1, 0.9, 0.2)),
       ("pinky", (0.2, 0.4, 1)), ("hand", (1, 1, 1)), ("lowerarm_twist", (0, 0.8, 0.8)), ("upperarm_twist", (0, 0.5, 0.5)),
       ("lowerarm", (0.45, 0.45, 0.45)), ("upperarm", (0.6, 0.2, 0.8)), ("clavicle", (0.8, 0.4, 0.6))]
names = {g.index: g.name for g in mesh.vertex_groups}
me = mesh.data
attr = me.color_attributes.new("dom", "FLOAT_COLOR", "POINT")
for v in me.vertices:
    c = (0.15, 0.15, 0.15)
    if v.groups:
        n = names[max(v.groups, key=lambda g: g.weight).group]
        c = next((col for pre, col in COL if n.startswith(pre)), c)
    attr.data[v.index].color = (*c, 1)
me.color_attributes.active_color = attr
cam = C.setup_camera(800)
bpy.context.scene.display.shading.color_type = "VERTEX"
for s in ("r", "l"):
    h = rig.matrix_world @ rig.pose.bones["hand_" + s].head
    m = rig.matrix_world @ rig.pose.bones["middle_02_" + s].head
    c = h.lerp(m, 0.5)
    for yaw, t in ((0, "front"), (90, "left"), (180, "back"), (270, "right")):
        C.shoot(cam, [mesh], os.path.join(out, "%s_w_hand_%s_%s.png" % (tag, s, t)), yaw, center=c, size=0.28)
    C.shoot(cam, [mesh], os.path.join(out, "%s_w_hand_%s_below.png" % (tag, s)), 0, pitch=-80, center=c, size=0.28)
C.shoot(cam, [mesh], os.path.join(out, "%s_w_front.png" % tag), 0)
print("S6W", tag)
