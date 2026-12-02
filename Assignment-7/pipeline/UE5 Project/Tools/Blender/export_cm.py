"""Re-exports a skinned character FBX in centimetres for Unreal (scale baked into the bones and the mesh), see
hero_cloak_lib.export_for_unreal. Editor tooling only.
usage: blender -b --factory-startup --python export_cm.py -- <in.fbx> <out.fbx>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import hero_cloak_lib as L

src, dst = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
meshes = [o for o in bpy.data.objects if o.type == "MESH"]
L.export_for_unreal(arm, meshes, dst)
print("EXPORTED", dst, [m.name for m in meshes])
