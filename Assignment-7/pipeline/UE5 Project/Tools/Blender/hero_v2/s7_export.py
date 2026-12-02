"""Hero v2, step 7: exports the rigged Hero for Unreal (centimetres, scale baked into bones and mesh:
hero_cloak_lib.export_for_unreal), one mesh, one material slot "M_Hero", then re-imports the file in an empty scene
and checks it (bones, size, armature scale, weights).
usage: blender -b --factory-startup --python-exit-code 1 -P s7_export.py -- <rig.blend> <out.fbx>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import bpy
import common as C
import hero_cloak_lib as HL

blend, dst = C.args()
bpy.ops.wm.open_mainfile(filepath=blend)
for o in list(bpy.data.objects):
    if o.name not in ("SKM_Hero", "root"):
        bpy.data.objects.remove(o)
mesh, rig = bpy.data.objects["SKM_Hero"], bpy.data.objects["root"]
mesh.data.materials.clear()
mesh.data.materials.append(bpy.data.materials.get("M_Hero") or bpy.data.materials.new("M_Hero"))
mesh.data.materials[0].name = "M_Hero"
HL.export_for_unreal(rig, [mesh], dst)
print("S7 exported", dst, os.path.getsize(dst))

C.empty_scene()
objs = C.import_fbx(dst)
arm = next(o for o in objs if o.type == "ARMATURE")
me = next(o for o in objs if o.type == "MESH")
lo, hi = C.bounds([me])
pel = arm.matrix_world @ arm.data.bones["pelvis"].head_local
print("S7 reimport: armature %s scale %s, bones %d, mesh %s verts %d groups %d slots %s, height %.3f m, pelvis z %.3f" % (
    arm.name, tuple(round(x, 4) for x in arm.scale), len(arm.data.bones), me.name, len(me.data.vertices),
    len(me.vertex_groups), [m.name for m in me.data.materials], hi.z - lo.z, pel.z))
