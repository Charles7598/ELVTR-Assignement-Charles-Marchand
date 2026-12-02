"""Renders skinned meshes in a pose taken from an animation FBX exported by Unreal (same skeleton bone names).
The pose is transferred bone by bone in world space as a delta from the rest pose, so bone axis conventions
of the two files do not matter. Editor tooling only.
usage: blender -b --factory-startup --python pose_check.py -- <anim.fbx> <frame> <out_dir> <tag> <mesh.fbx> [<mesh.fbx> ...]"""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix
import hero_cloak_lib as L

args = sys.argv[sys.argv.index("--") + 1:]
anim_fbx, frame, out, tag, meshes = args[0], int(args[1]), args[2], args[3], args[4:]

bpy.ops.wm.read_factory_settings(use_empty=True)
targets = []
for path in meshes:
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    targets.append((next(o for o in new if o.type == "ARMATURE"), [o for o in new if o.type == "MESH"]))
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=anim_fbx)
src = next(o for o in bpy.data.objects if o not in before and o.type == "ARMATURE")
for o in bpy.data.objects:
    if o in before or o is src:
        continue
    if o.type == "MESH":
        o.hide_render = True
bpy.context.scene.frame_set(frame)
bpy.context.view_layer.update()
for arm, _ in targets + [(src, [])]:
    hb = arm.data.bones.get("hand_l")
    print("DIAG %s world=%s rest hand_l=%s pose hand_l=%s" % (
        arm.name, [round(x, 3) for x in arm.matrix_world.to_scale()],
        tuple(round(x, 3) for x in (arm.matrix_world @ hb.matrix_local).translation),
        tuple(round(x, 3) for x in (arm.matrix_world @ arm.pose.bones["hand_l"].matrix).translation)))


def depth(b):
    d = 0
    while b.parent:
        b = b.parent; d += 1
    return d


for arm, _ in targets:
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="POSE")
    for b in sorted(arm.data.bones, key=depth):
        sb = src.data.bones.get(b.name)
        if not sb:
            continue
        s_rest = src.matrix_world @ sb.matrix_local
        s_pose = src.matrix_world @ src.pose.bones[b.name].matrix
        t_rest = arm.matrix_world @ b.matrix_local
        rot = (s_pose.to_3x3() @ s_rest.to_3x3().inverted() @ t_rest.to_3x3()).to_4x4()
        # positions follow the target's own hierarchy (the anim file's root may be offset or scaled);
        # only the top bones take the animated displacement, scaled to the target
        if b.parent is None or b.parent.parent is None:
            s_scale = src.matrix_world.to_scale()[0] / max(1e-6, arm.matrix_world.to_scale()[0])
            pos = t_rest.translation + (s_pose.translation - s_rest.translation)
        else:
            pos = (arm.matrix_world @ arm.pose.bones[b.name].matrix).translation
        world = Matrix.Translation(pos) @ rot
        arm.pose.bones[b.name].matrix = arm.matrix_world.inverted() @ world
        bpy.context.view_layer.update()
    bpy.ops.object.mode_set(mode="OBJECT")

sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "STUDIO"
sc.display.shading.color_type = "OBJECT"
src.hide_render = True
for arm, ms in targets:
    for i, m in enumerate(ms):
        m.color = (0.55, 0.6, 0.7, 1) if i == 0 else (0.3, 0.8, 0.7, 1)
cam = L.setup_render(800)
main = targets[0][1][0]
for yaw, name in ((0, "front"), (90, "left"), (180, "back"), (270, "right")):
    L.render_view(cam, main, os.path.join(out, "%s_%s.png" % (tag, name)), yaw)
print("POSE rendered", tag)
