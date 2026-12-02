import bpy, sys, os, math
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C
T = r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_Meshy_v3/Meshy_AI__1102125424_texture"
C.TEX = {"base": T + ".png", "metallic": T + "_metallic.png", "normal": T + "_normal.png", "roughness": T + "_roughness.png"}
out = C.args()[0]
C.empty_scene()
objs = C.import_fbx(r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_AccuRIG/SKM_Hero_AccuRIG.fbx")
m = next(o for o in objs if o.type == "MESH"); m.data.materials.clear(); m.data.materials.append(C.textured_material())
cam = C.setup_camera(1000)
def shot(n, loc, rot, scale):
    cam.location = loc; cam.rotation_euler = rot; cam.data.ortho_scale = scale
    bpy.context.scene.render.filepath = os.path.join(out, n + ".png"); bpy.ops.render.render(write_still=True)
# front (camera at -Y looking +Y): image x -> world x, image y -> world z
shot("R_front", (-0.3, -3, 1.2), (math.radians(90), 0, 0), 0.6)
shot("R_back", (-0.3, 3, 1.2), (math.radians(90), 0, math.radians(180)), 0.6)
shot("L_front", (0.35, -3, 1.0), (math.radians(90), 0, 0), 0.8)
shot("L_side", (3, 0, 1.0), (math.radians(90), 0, math.radians(90)), 0.8)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "acc_src.blend"))
