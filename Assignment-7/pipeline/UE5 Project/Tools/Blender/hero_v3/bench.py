"""Hero test bench (designer rule, 2026-11-02): renders the AccuRIG Hero on the retargeted bench clips
(Tools/Python/hero_bench_retarget.py) with close-ups of the hands, elbows, neck/head, shoulders and cloak.
One contact sheet per clip and frame: full front, full back 3/4, cursed hand (right), gloved hand (left), head/shoulders.
usage: blender -b --factory-startup --python-exit-code 1 -P bench.py -- <hero fbx> <bench fbx dir> <out dir> [fractions] [texture base path]"""
import os, sys, math
import bpy
import numpy as np
from mathutils import Vector
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C

a = C.args()
hero_fbx, bench_dir, out = a[0], a[1], a[2]
fractions = [float(x) for x in a[3].split(",")] if len(a) > 3 else [0.35, 0.7]
os.makedirs(out, exist_ok=True)
T = a[4] if len(a) > 4 else r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_Meshy_v3/Meshy_AI__1102125424_texture"
C.TEX = {"base": T + ".png", "metallic": T + "_metallic.png", "normal": T + "_normal.png", "roughness": T + "_roughness.png"}

C.empty_scene()
objs = C.import_fbx(hero_fbx)
rig = next(o for o in objs if o.type == "ARMATURE")
mesh = next(o for o in objs if o.type == "MESH")
mesh.data.materials.clear()
mesh.data.materials.append(C.textured_material())
sc = bpy.context.scene
RES = 520
cam = C.setup_camera(RES)
cam.data.type = "PERSP"
cam.data.lens = 50


def bone_pos(name, tail=False):
    pb = rig.pose.bones[name]
    return rig.matrix_world @ (pb.tail if tail else pb.head)


def look(target, direction, dist):
    d = Vector(direction).normalized()
    cam.location = target + d * dist
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()


def render():
    path = os.path.join(out, "_tmp.png")
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(path, check_existing=False)
    px = np.array(img.pixels[:], dtype=np.float32).reshape(RES, RES, 4)
    bpy.data.images.remove(img)
    return px


def sheet(name):
    """Front is -Y (AccuRIG export). Hero's right hand = cursed arm."""
    hips = bone_pos("pelvis")
    tiles = []
    look(hips + Vector((0, 0, -0.05)), (0, -1, 0.05), 3.4); tiles.append(render())
    look(hips + Vector((0, 0, -0.05)), (0.7, 0.7, 0.15), 3.4); tiles.append(render())
    hr = (bone_pos("hand_r") + bone_pos("middle_02_r")) / 2
    look(hr, (-0.6, -0.8, 0.2), 0.55); tiles.append(render())
    hl = (bone_pos("hand_l") + bone_pos("middle_02_l")) / 2
    look(hl, (0.6, -0.8, 0.2), 0.55); tiles.append(render())
    look(bone_pos("neck_02"), (0.3, -1, 0.15), 0.9); tiles.append(render())
    el = bone_pos("lowerarm_r")
    look(el, (-0.5, 0.6, 0.3), 0.7); tiles.append(render())
    grid = np.concatenate([np.concatenate(tiles[:3], axis=1), np.concatenate(tiles[3:], axis=1)], axis=0)
    h, w = grid.shape[:2]
    img = bpy.data.images.new(name, w, h)
    img.pixels = grid.ravel()
    img.filepath_raw = os.path.join(out, name + ".png")
    img.file_format = "PNG"
    img.save()
    bpy.data.images.remove(img)


sheet("00_rest")
for f in sorted(os.listdir(bench_dir)):
    if not f.lower().endswith(".fbx"):
        continue
    new = C.import_fbx(os.path.join(bench_dir, f))
    src = next((o for o in new if o.type == "ARMATURE"), None)
    act = src.animation_data.action if src and src.animation_data else None
    if act is None:
        print("BENCH no action in", f)
        continue
    rig.animation_data_create()
    rig.animation_data.action = act
    if hasattr(rig.animation_data, "action_slot") and act.slots:
        rig.animation_data.action_slot = act.slots[0]
    for o in new:
        bpy.data.objects.remove(o)
    f0, f1 = act.frame_range
    for fr in fractions:
        frame = int(round(f0 + (f1 - f0) * fr))
        sc.frame_set(frame)
        sheet("%s_%02d" % (os.path.splitext(f)[0], int(fr * 100)))
    print("BENCH", f, "frames", f0, f1)
