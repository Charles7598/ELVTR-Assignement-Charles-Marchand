"""Hero v2, step 2: cleans the Meshy source and decimates it to the game budget (blender-game-optimization:
make_lods cleanup + COLLAPSE decimate, no symmetry: the cursed arm makes the body asymmetric). Saves a .blend.
usage: blender -b --factory-startup --python-exit-code 1 -P s2_decimate.py -- <out_dir> [target_tris]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import common as C
sys.path.insert(0, C.SKILLS + "/blender-game-optimization/scripts")
import make_lods

a = C.args()
out = a[0]
target = int(a[1]) if len(a) > 1 else 90000
C.empty_scene()
mesh = next(o for o in C.import_fbx(C.SRC_FBX) if o.type == "MESH")
mesh.name = "SKM_Hero"
mesh.data.name = "SKM_Hero"
removed = make_lods.cleanup(mesh)
src_tris = make_lods.bx.mesh_tris(mesh, evaluated=False)
d = mesh.modifiers.new("Decimate", "DECIMATE")
d.decimate_type = "COLLAPSE"
d.ratio = target / src_tris
d.use_collapse_triangulate = True
with bpy.context.temp_override(object=mesh, active_object=mesh, selected_objects=[mesh], selected_editable_objects=[mesh]):
    bpy.ops.object.modifier_apply(modifier=d.name)
tris = make_lods.bx.mesh_tris(mesh, evaluated=False)
mesh.data.materials.clear()
mesh.data.materials.append(C.textured_material())
print("S2 cleanup removed %d verts; tris %d -> %d (ratio %.4f), verts %d" % (removed, src_tris, tris, d.ratio if False else target / src_tris, len(mesh.data.vertices)))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "hero_v2_s2.blend"))
cam = C.setup_camera(900)
for yaw, tag in ((0, "front"), (90, "left"), (180, "back")):
    C.shoot(cam, [mesh], os.path.join(out, "dec_%s.png" % tag), yaw)
lo, hi = C.bounds([mesh])
# close-ups: head/mask, cursed hand (character right = -X), left hand
from mathutils import Vector
H = hi.z - lo.z
C.shoot(cam, [mesh], os.path.join(out, "dec_head.png"), 0, center=Vector((0, 0, lo.z + 0.9 * H)), size=0.35)
C.shoot(cam, [mesh], os.path.join(out, "dec_handR.png"), 0, center=Vector((lo.x + 0.07, 0, lo.z + 0.42 * H)), size=0.35)
C.shoot(cam, [mesh], os.path.join(out, "dec_handL.png"), 0, center=Vector((hi.x - 0.1, 0, lo.z + 0.45 * H)), size=0.35)
print("S2 done")
