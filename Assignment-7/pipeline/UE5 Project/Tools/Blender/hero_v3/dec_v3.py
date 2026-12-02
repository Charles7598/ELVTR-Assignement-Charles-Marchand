import bpy, sys, os, shutil
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C
sys.path.insert(0, C.SKILLS + "/blender-game-optimization/scripts")
import make_lods
src, out = C.args()
bpy.ops.wm.open_mainfile(filepath=src)
m = bpy.data.objects["Mesh_0"]; m.name = m.data.name = "SKM_Hero"
removed = make_lods.cleanup(m)
t0 = make_lods.bx.mesh_tris(m, evaluated=False)
d = m.modifiers.new("D", "DECIMATE"); d.decimate_type = "COLLAPSE"; d.ratio = 90000 / t0; d.use_collapse_triangulate = True
with bpy.context.temp_override(object=m, active_object=m, selected_objects=[m], selected_editable_objects=[m]):
    bpy.ops.object.modifier_apply(modifier="D")
print("DEC removed %d, tris %d -> %d, verts %d" % (removed, t0, make_lods.bx.mesh_tris(m, evaluated=False), len(m.data.vertices)))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.path.dirname(src), "v3_s2.blend"))
for img in bpy.data.images:
    p = bpy.path.abspath(img.filepath)
    if os.path.exists(p): shutil.copy(p, os.path.join(os.path.dirname(out), os.path.basename(p)))
bpy.ops.export_scene.fbx(filepath=out, object_types={'MESH'}, path_mode='COPY', embed_textures=True)
print("DEC exported", out, os.path.getsize(out))
