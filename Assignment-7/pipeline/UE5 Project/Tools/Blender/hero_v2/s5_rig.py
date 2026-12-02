"""Hero v2, step 5: rig.
  1. fitted armature: a copy of the UE5 Mannequin skeleton (SK_Mannequin, from an Unreal-exported FBX), every bone at
     its fitted joint (joints.json) and turned by the smallest rotation that points it along the body's limb
  2. skinning: blender-character-rigging bind_mesh (bone heat, voxel-proxy fallback), 4 influences, normalized;
     root / ik / interaction / center_of_mass bones do not deform (as on Manny)
  3. the body is posed into Manny's exact rest pose (each bone back to Manny's own orientation), the pose is applied to
     the mesh and becomes the rest pose: the final bones carry Manny's rest orientations unchanged, so every animation
     of the shared skeleton moves this body like it moves Manny
usage: blender -b --factory-startup --python-exit-code 1 -P s5_rig.py -- <s2.blend> <ref_anim.fbx> <joints.json> <out.blend>"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
import common as C
sys.path.insert(0, C.SKILLS + "/blender-character-rigging/scripts")
import bind_mesh

blend, ref_fbx, joints_path, out_blend = C.args()
bpy.ops.wm.open_mainfile(filepath=blend)
mesh = bpy.data.objects["SKM_Hero"]
P = {k: Vector(v) for k, v in json.load(open(joints_path)).items()}

new = C.import_fbx(ref_fbx)
ref = next(o for o in new if o.type == "ARMATURE")
for o in new:
    if o is not ref:
        bpy.data.objects.remove(o)
ref.animation_data_clear()
for pb in ref.pose.bones:
    pb.matrix_basis = Matrix()
with bpy.context.temp_override(object=ref, active_object=ref, selected_objects=[ref], selected_editable_objects=[ref]):
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
ref.name = "REF_Manny"
bones = ref.data.bones
R = {b.name: b.head_local.copy() for b in bones}
RM = {b.name: b.matrix_local.copy() for b in bones}  # armature space (= world, transforms applied)
RT = {b.name: b.tail_local.copy() for b in bones}

NO_DEFORM = ("ik_", "interaction", "center_of_mass")
MAIN_CHILD = {"pelvis": "spine_01", "spine_05": "neck_01", "neck_02": "head", "hand_l": "middle_metacarpal_l",
              "hand_r": "middle_metacarpal_r"}


def main_child(b):
    if b.name in MAIN_CHILD and MAIN_CHILD[b.name] in R:
        return MAIN_CHILD[b.name]
    kids = [c for c in b.children if "twist" not in c.name and not c.name.startswith(NO_DEFORM)]
    if not kids:
        return None
    return max(kids, key=lambda c: (R[c.name] - R[b.name]).length).name


# rotation per bone: smallest turn from Manny's direction to the fitted one
Q = {}
for b in sorted(bones, key=lambda b: len(b.parent_recursive)):
    c = main_child(b)
    target = None
    if c:
        dR, dF = R[c] - R[b.name], P[c] - P[b.name]
    elif "_tip_" + b.name in P:
        dR, dF = RT[b.name] - R[b.name], P["_tip_" + b.name] - P[b.name]
    else:
        dR = dF = None
    if dR is not None and dR.length > 1e-4 and dF.length > 1e-4 and not b.name.startswith(NO_DEFORM):
        Q[b.name] = dR.rotation_difference(dF)
    else:
        Q[b.name] = Q[b.parent.name] if b.parent else Matrix().to_quaternion()

fit = ref.copy()
fit.data = ref.data.copy()
fit.name = "root"
fit.data.name = "root"
bpy.context.scene.collection.objects.link(fit)
with bpy.context.temp_override(object=fit, active_object=fit, selected_objects=[fit], selected_editable_objects=[fit]):
    bpy.ops.object.mode_set(mode="EDIT")
    eb = fit.data.edit_bones
    for b in eb:
        rot = Q[b.name].to_matrix() @ RM[b.name].to_3x3()
        length = b.length
        b.matrix = Matrix.Translation(P[b.name]) @ rot.to_4x4()
        b.length = length
        b.use_connect = False
    bpy.ops.object.mode_set(mode="OBJECT")
for b in fit.data.bones:
    b.use_deform = not b.name.startswith(NO_DEFORM)
print("S5 fitted armature: %d bones, %d deform" % (len(fit.data.bones), sum(b.use_deform for b in fit.data.bones)))

# Skinning on a weighting armature: same bone names and joints, but each bone's segment (head -> tail, what bone heat
# measures) runs from its joint to the next joint along the body. Manny's bones as imported in Blender do not point
# at their child (the hand and metacarpals point backward), so heat weights computed on them land on the wrong skin.
# The twist bones cut their limb into consecutive sections, as on Manny.
SEGMENTS = (("upperarm", "upperarm_twist_01", "upperarm_twist_02", "lowerarm"),
            ("lowerarm", "lowerarm_twist_02", "lowerarm_twist_01", "hand"),
            ("thigh", "thigh_twist_01", "thigh_twist_02", "calf"),
            ("calf", "calf_twist_02", "calf_twist_01", "foot"))
TAIL = {}
for s in ("l", "r"):
    for seg in SEGMENTS:
        names = ["%s_%s" % (n, s) for n in seg]
        present = [n for n in names[:-1] if n in P]
        present.sort(key=lambda n: (P[n] - P[names[0]]).length)
        for a_, b_ in zip(present, present[1:] + [names[-1]]):
            TAIL[a_] = P[b_]
    TAIL["clavicle_" + s] = P["upperarm_" + s]
    TAIL["hand_" + s] = P["middle_01_" + s]
    TAIL["foot_" + s] = P["ball_" + s]
    TAIL["ball_" + s] = P["ball_" + s] + (P["ball_" + s] - P["foot_" + s]).normalized() * 0.05
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        if "%s_metacarpal_%s" % (f, s) in P:
            TAIL["%s_metacarpal_%s" % (f, s)] = P["%s_01_%s" % (f, s)]
        TAIL["%s_01_%s" % (f, s)] = P["%s_02_%s" % (f, s)]
        TAIL["%s_02_%s" % (f, s)] = P["%s_03_%s" % (f, s)]
        TAIL["%s_03_%s" % (f, s)] = P.get("_tip_%s_03_%s" % (f, s), P["%s_03_%s" % (f, s)] + (P["%s_03_%s" % (f, s)] - P["%s_02_%s" % (f, s)]))
for a_, b_ in (("pelvis", "spine_01"), ("spine_01", "spine_02"), ("spine_02", "spine_03"), ("spine_03", "spine_04"),
               ("spine_04", "spine_05"), ("spine_05", "neck_01"), ("neck_01", "neck_02"), ("neck_02", "head")):
    TAIL[a_] = P[b_]
TAIL["head"] = P["head"] + Vector((0, 0, 0.17))
wd = bpy.data.armatures.new("W")
w_arm = bpy.data.objects.new("W", wd)
bpy.context.scene.collection.objects.link(w_arm)
with bpy.context.temp_override(object=w_arm, active_object=w_arm, selected_objects=[w_arm], selected_editable_objects=[w_arm]):
    bpy.context.view_layer.objects.active = w_arm
    bpy.ops.object.mode_set(mode="EDIT")
    for b in fit.data.bones:
        if b.name.startswith(NO_DEFORM):
            continue
        e = wd.edit_bones.new(b.name)
        e.head = P[b.name]
        t = TAIL.get(b.name)
        if t is None or (t - P[b.name]).length < 0.005:
            t = P[b.name] + Vector((0, 0, 0.02))
        e.tail = t
    bpy.ops.object.mode_set(mode="OBJECT")
missing_tail = [b.name for b in fit.data.bones if b.use_deform and b.name not in TAIL]
print("S5 weighting armature: %d bones (no explicit segment: %s)" % (len(wd.bones), missing_tail))
res = bind_mesh.run(armature=w_arm.name, meshes=[mesh.name], method="auto", limit=4, clean=0.01)
print("S5 bind", res)

# A finger bone only drives skin beyond its own joint (along its segment): bone heat gave the thumb's first bone the
# wrist and the end of the forearm (its joint sits next to the wrist) and left the hand bone almost nothing. Weight
# found more than BEHIND before a finger joint goes to the first ancestor the vertex is not behind, i.e. the hand.
BEHIND = 0.005
FINGERS = ("thumb", "index", "middle", "ring", "pinky")
seg = {n: (P[n], (TAIL[n] - P[n]).normalized()) for n in TAIL}
parent = {b.name: b.parent.name if b.parent else None for b in fit.data.bones}
gname = {g.index: g.name for g in mesh.vertex_groups}
snapshot = [(v.index, mesh.matrix_world @ v.co, [(gname[g.group], g.weight) for g in v.groups]) for v in mesh.data.vertices]
moved = 0
for vi, p, ws in snapshot:
    for name, w in ws:
        if not name.startswith(FINGERS) or w <= 0:
            continue
        h, d = seg[name]
        side = name[-1]
        wrist = P["hand_" + side]
        up = (P["lowerarm_" + side] - wrist).normalized()
        if (p - wrist).dot(up) > 0:  # on the forearm side of the wrist: never a finger
            mesh.vertex_groups[name].remove([vi])
            mesh.vertex_groups["hand_" + side].add([vi], w, "ADD")
            moved += 1
            continue
        if (p - h).dot(d) >= -BEHIND:
            continue
        par = parent[name]
        while par.startswith(FINGERS) and (p - seg[par][0]).dot(seg[par][1]) < -BEHIND:
            par = parent[par]
        mesh.vertex_groups[name].remove([vi])
        (mesh.vertex_groups.get(par) or mesh.vertex_groups.new(name=par)).add([vi], w, "ADD")
        moved += 1
bind_mesh.cleanup(mesh, limit=4, clean=0.01)
print("S5 finger weights behind their joint moved to the parent: %d" % moved)

# Cloak strips hanging along an arm: bone heat weighted them to the arm, the hand, even the thumb, so they would
# follow the arm like glued sleeves. A vertex weighted to the arm but outside the arm's own volume (radius measured
# by interior sections along it, x ARM_MARGIN + ARM_PAD) takes the weights of the nearest vertex that is weighted
# to the torso: the strips hang from the torso like the rest of the cloak.
import fit as Fit
from mathutils.kdtree import KDTree
ARM_MARGIN, ARM_PAD = 1.3, 0.012
ARM_BONES = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
body = Fit.Body(mesh)
# only the cloak: classified by its texture colour (olive cloth), as for the old cloak scripts
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import hero_cloak_lib as HL
CLOTH = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3)
cloak, _ = HL.cloth_mask(HL.vertex_colors_from_texture(mesh, C.TEX["base"]), HL.neighbours(mesh), CLOTH)
print("S5 cloak vertices (texture): %d" % sum(cloak))
gname = {g.index: g.name for g in mesh.vertex_groups}
snapshot = [(v.index, mesh.matrix_world @ v.co, {gname[g.group]: g.weight for g in v.groups}) for v in mesh.data.vertices]
LEG_BONES = ("thigh", "calf", "foot", "ball")
torso = [(vi, p, ws) for vi, p, ws in snapshot if ws and not any(n.startswith(ARM_BONES + LEG_BONES) for n in ws)]
kd = KDTree(len(torso))
for k_, (vi, p, ws) in enumerate(torso):
    kd.insert(p, k_)
kd.balance()
fixed = 0
moved_set = set()
for s in ("l", "r"):
    tips = [P.get("_tip_%s_03_%s" % (f, s)) for f in ("index", "middle", "ring", "pinky")]
    fingers_end = sum([t for t in tips if t is not None], Vector()) / max(1, len([t for t in tips if t is not None]))
    chain = [P["upperarm_" + s], P["lowerarm_" + s], P["hand_" + s], fingers_end]
    radius = []
    for a_, b_ in zip(chain, chain[1:]):
        prof = []
        for f in (0.15, 0.35, 0.5, 0.65, 0.85):
            cen, area, _ = body.section(a_.lerp(b_, f), b_ - a_, 0.1, seed=a_.lerp(b_, f))
            prof.append((area / 3.14159) ** 0.5 if area > 0 else 0.03)
        radius.append(max(prof))
    def outside(p):
        best = None
        for (a_, b_), r in zip(zip(chain, chain[1:]), radius):
            d = b_ - a_
            t = max(0.0, min(1.0, (p - a_).dot(d) / d.length_squared))
            dist = (p - a_.lerp(b_, t)).length
            ok = dist <= r * ARM_MARGIN + ARM_PAD
            best = ok if best is None else (best or ok)
        return not best
    for vi, p, ws in snapshot:
        if not ws or not cloak[vi]:
            continue
        side_arm = sum(w for n, w in ws.items() if n.startswith(ARM_BONES) and n.endswith("_" + s))
        on_hand = any(n.startswith(ARM_BONES[2:]) and n.endswith("_" + s) for n in ws)  # hands are never cloth
        if not on_hand and (side_arm < 0.5 or not outside(p)):
            continue
        src = torso[kd.find(p)[1]][2]
        for n in ws:
            mesh.vertex_groups[n].remove([vi])
        for n, w in src.items():
            mesh.vertex_groups[n].add([vi], w, "REPLACE")
        moved_set.add(vi)
        fixed += 1
    # the strips' tips are darker and partly missed by the colour classification: a vertex still on the arm,
    # outside the arm's volume, whose neighbours mostly moved, follows them (repeated along the strip)
    for _ in range(12):
        grew = 0
        for vi, p, ws in snapshot:
            if vi in moved_set or not ws:
                continue
            if not any(n.startswith(ARM_BONES) and n.endswith("_" + s) for n in ws) or not outside(p):
                continue
            nb = body.adj[vi]
            if not nb or sum(1 for j in nb if j in moved_set) * 2 < len(nb):
                continue
            src = torso[kd.find(p)[1]][2]
            for n in [gname[g_.group] for g_ in mesh.data.vertices[vi].groups]:
                mesh.vertex_groups[n].remove([vi])
            for n, w in src.items():
                mesh.vertex_groups[n].add([vi], w, "REPLACE")
            moved_set.add(vi)
            grew += 1
        fixed += grew
        if not grew:
            break
    print("S5 arm %s: radii %s" % (s, ["%.3f" % r for r in radius]))
bind_mesh.cleanup(mesh, limit=4, clean=0.01)
print("S5 cloak vertices outside the arms moved to the torso weights: %d" % fixed)
# the strips over the thighs: the legs are not cloth either (a strip tip on the thigh and its root on the torso
# stretched into a needle in a lunge)
legs = 0
for vi, p, ws in snapshot:
    if cloak[vi] and ws and any(n.startswith(LEG_BONES) for n in ws):
        src = torso[kd.find(p)[1]][2]
        for n in [gname[g_.group] for g_ in mesh.data.vertices[vi].groups]:
            mesh.vertex_groups[n].remove([vi])
        for n, w in src.items():
            mesh.vertex_groups[n].add([vi], w, "REPLACE")
        legs += 1
bind_mesh.cleanup(mesh, limit=4, clean=0.01)
print("S5 cloak vertices on the legs moved to the torso weights: %d" % legs)
for m_ in [m_ for m_ in mesh.modifiers if m_.type == "ARMATURE"]:
    mesh.modifiers.remove(m_)
mesh.parent = None
bpy.data.objects.remove(w_arm)
m_ = mesh.modifiers.new("Armature", "ARMATURE")
m_.object = fit
mesh.parent = fit
mesh.matrix_parent_inverse = fit.matrix_world.inverted()


# repose into Manny's rest pose: every pose bone back to Manny's own orientation, at the head its parents give it
bpy.context.view_layer.objects.active = fit
with bpy.context.temp_override(object=fit, active_object=fit, selected_objects=[fit], selected_editable_objects=[fit]):
    bpy.ops.object.mode_set(mode="POSE")
    for b in sorted(fit.pose.bones, key=lambda b: len(b.parent_recursive)):
        head = b.head.copy()  # current posed head (parents already turned)
        b.matrix = Matrix.Translation(head) @ RM[b.name].to_3x3().to_4x4()
        bpy.context.view_layer.update()
    bpy.ops.object.mode_set(mode="OBJECT")
arm_mod = next(m for m in mesh.modifiers if m.type == "ARMATURE")
with bpy.context.temp_override(object=mesh, active_object=mesh, selected_objects=[mesh], selected_editable_objects=[mesh]):
    bpy.ops.object.modifier_apply(modifier=arm_mod.name)
with bpy.context.temp_override(object=fit, active_object=fit, selected_objects=[fit], selected_editable_objects=[fit]):
    bpy.ops.object.mode_set(mode="POSE")
    bpy.ops.pose.armature_apply(selected=False)
    bpy.ops.object.mode_set(mode="OBJECT")
m = mesh.modifiers.new("Armature", "ARMATURE")
m.object = fit

# check: rest orientations against Manny's
worst = max(((fit.data.bones[n].matrix_local.to_quaternion().rotation_difference(RM[n].to_quaternion()).angle * 57.2958, n)
             for n in R), key=lambda x: x[0])
print("S5 largest rest orientation difference with Manny: %.3f deg (%s)" % worst)
heads = {b.name: b.head_local for b in fit.data.bones}
print("S5 heads: pelvis %s hand_r %s foot_r %s head %s" % tuple(C_ for C_ in (
    tuple(round(x, 3) for x in heads["pelvis"]), tuple(round(x, 3) for x in heads["hand_r"]),
    tuple(round(x, 3) for x in heads["foot_r"]), tuple(round(x, 3) for x in heads["head"]))))
lo, hi = C.bounds([mesh])
print("S5 reposed body bounds", tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi))
bpy.ops.wm.save_as_mainfile(filepath=out_blend)
print("S5 saved", out_blend)
