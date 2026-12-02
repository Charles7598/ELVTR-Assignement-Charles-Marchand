"""Hero v2: skin and skeleton checks (the blender-character-rigging rig_check.py checks, re-done here because that
script uses collection slicing that Blender 5.2 rejects). Prints CHECK lines; exits 1 on an error.
usage: blender -b <rig.blend> --factory-startup -P check_rig.py -- <ref_anim.fbx>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import common as C

ref_fbx = C.args()[0]
mesh = bpy.data.objects["SKM_Hero"]
rig = bpy.data.objects["root"]
errors = []
deform = {b.name for b in rig.data.bones if b.use_deform}
names = {g.index: g.name for g in mesh.vertex_groups}
unw = over = unnorm = nondef = 0
for v in mesh.data.vertices:
    ws = [(names[g.group], g.weight) for g in v.groups if g.weight > 1e-4]
    d = [w for n, w in ws if n in deform]
    unw += not d
    over += len(d) > 4
    unnorm += bool(d) and abs(sum(d) - 1) > 0.01
    nondef += any(n not in deform for n, _ in ws)
print("CHECK verts %d: unweighted %d, >4 influences %d, not normalized %d, on non-deform bones %d" % (
    len(mesh.data.vertices), unw, over, unnorm, nondef))
for n, c in (("unweighted", unw), (">4 influences", over), ("not normalized", unnorm), ("non-deform weights", nondef)):
    if c:
        errors.append("%d %s" % (c, n))
if any(abs(s - 1) > 1e-4 for s in rig.scale) or any(abs(r) > 1e-4 for r in rig.rotation_euler):
    errors.append("armature transform not applied")
empty = [b for b in deform if b not in mesh.vertex_groups]
print("CHECK bones %d (deform %d), deform bones without a group: %s" % (len(rig.data.bones), len(deform), empty[:8]))
new = C.import_fbx(ref_fbx)
ref = next(o for o in new if o.type == "ARMATURE")
ref.animation_data_clear()
mw = ref.matrix_world
missing = [b.name for b in ref.data.bones if b.name not in rig.data.bones]
extra = [b.name for b in rig.data.bones if b.name not in ref.data.bones]
parents = [b.name for b in rig.data.bones if b.name in ref.data.bones and
           (b.parent.name if b.parent else None) != (ref.data.bones[b.name].parent.name if ref.data.bones[b.name].parent else None)]
worst = max((((mw.to_3x3() @ ref.data.bones[b.name].matrix_local.to_3x3()).to_quaternion().rotation_difference(
    b.matrix_local.to_quaternion()).angle * 57.2958, b.name) for b in rig.data.bones if b.name in ref.data.bones))
print("CHECK vs SK_Mannequin: missing %s extra %s parent changes %s, largest rest orientation difference %.4f deg (%s)" % (
    missing, extra, parents, worst[0], worst[1]))
if missing or extra or parents or worst[0] > 0.01:
    errors.append("skeleton differs from SK_Mannequin")
lo, hi = C.bounds([mesh])
print("CHECK body bounds", tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi))
print("CHECK", "PASS" if not errors else "FAIL %s" % errors)
sys.exit(1 if errors else 0)
