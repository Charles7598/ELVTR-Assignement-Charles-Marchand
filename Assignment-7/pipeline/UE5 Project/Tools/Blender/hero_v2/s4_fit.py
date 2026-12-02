"""Hero v2, step 4: fits the UE5 Mannequin joints into the decimated body (see fit.py). Writes joints.json (world
positions in metres, Blender axes) and renders the joints over the mesh in x-ray.
usage: blender -b --factory-startup --python-exit-code 1 -P s4_fit.py -- <s2.blend> <ref_anim.fbx> <out_dir>"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector
import common as C
import fit as F

blend, ref_fbx, out = C.args()
bpy.ops.wm.open_mainfile(filepath=blend)
mesh = bpy.data.objects["SKM_Hero"]
new = C.import_fbx(ref_fbx)
ref = next(o for o in new if o.type == "ARMATURE")
for o in new:
    if o is not ref:
        bpy.data.objects.remove(o)
bones = ref.data.bones
R = {b.name: ref.matrix_world @ b.head_local for b in bones}
RT = {b.name: ref.matrix_world @ b.tail_local for b in bones}
body = F.Body(mesh)
log = []
P = {}
P_root = Vector((0, 0, 0))

# arms (A-pose close to Manny's: Manny joints are good seeds)
for s in ("l", "r"):
    a, b, c = F.limb(body, R["upperarm_" + s], R["lowerarm_" + s], R["hand_" + s], 0.09, log, "arm_" + s)
    P["upperarm_" + s], P["lowerarm_" + s], P["hand_" + s] = a, b, c
s_up = (P["upperarm_l"].z + P["upperarm_r"].z) / 2 / R["upperarm_l"].z
log.append("torso scale (shoulder height ratio) %.3f" % s_up)

# spine, neck, head: horizontal interior sections at Manny's heights scaled to the body, centred on x = 0
for n in ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head"):
    z = R[n].z * s_up
    cen, area, _ = body.section(Vector((0, R[n].y, z)), Vector((0, 0, 1)), 0.16, step=0.006)
    y = cen.y if cen is not None else R[n].y
    P[n] = Vector((0, y, z))
    log.append("%s: y %.3f (manny %.3f) area %.4f" % (n, y, R[n].y, area))

# legs. The right leg is fitted (the cloak strips hang along the left one and bias its sections), the left one is
# its mirror (the legs are symmetric on this model). The hip sits inside the pelvis at Manny's offset from it; the
# ankle is the centre of the boot at Manny's ankle height; the ball is 62 % of the way from the ankle to the toe tip,
# at Manny's ball height.
a, b, c = F.limb(body, R["thigh_r"], R["calf_r"], R["foot_r"], 0.12, log, "leg_r", end_window=(0.7, 0.98))
hip = P["pelvis"] + (R["thigh_r"] - R["pelvis"]) * s_up
p0, d, _ = F.limb_axis(body, hip, c, 0.12, [0.3, 0.45, 0.6, 0.75, 0.9])
ankle_z = R["foot_r"].z * s_up
t = (ankle_z - p0.z) / d.z
cen, area, _ = body.section(p0 + d * t, Vector((0, 0, 1)), 0.1, seed=p0 + d * t)
ankle = cen if cen is not None else p0 + d * t
ankle.z = ankle_z
f_mid = (R["calf_r"] - R["thigh_r"]).dot(R["foot_r"] - R["thigh_r"]) / (R["foot_r"] - R["thigh_r"]).length_squared
knee = F.recentre(body, hip.lerp(ankle, f_mid), d, 0.12)
foot_pts = [v for v in body.verts if v.z < 0.06 and abs(v.x - ankle.x) < 0.07]
toe_y = min(v.y for v in foot_pts)
ball = Vector((ankle.x, ankle.y + (toe_y - ankle.y) * 0.62, max(R["ball_r"].z * s_up, 0.025)))
log.append("leg_r: hip %s knee %s ankle %s ball %s toe y %.3f" % (F.fmt(hip), F.fmt(knee), F.fmt(ankle), F.fmt(ball), toe_y))
for n, v in (("thigh", hip), ("calf", knee), ("foot", ankle), ("ball", ball)):
    P[n + "_r"] = v
    P[n + "_l"] = Vector((-v.x, v.y, v.z))
for s in ("l", "r"):
    n = "clavicle_" + s
    P[n] = P["spine_05"] + (R[n] - R["spine_05"]) * s_up

for line in log:
    print("S4", line)
log.clear()
# hands: Manny's hand layout rotated onto the fitted forearm, then each finger followed to its tip on the mesh
for s in ("l", "r"):
    hand, low = P["hand_" + s], P["lowerarm_" + s]
    q = (R["hand_" + s] - R["lowerarm_" + s]).rotation_difference(hand - low)
    k = (hand - low).length / (R["hand_" + s] - R["lowerarm_" + s]).length
    def mapped(n):
        return hand + q @ ((R[n] - R["hand_" + s]) * k)
    hand_dir = (hand - low).normalized()
    region = {i[1] for i in body.kd.find_range(hand, 0.26) if (body.verts[i[1]] - hand).dot(hand_dir) > -0.01}
    wrist_v = min(region, key=lambda i: (body.verts[i] - hand).length)
    dist, _ = body.geodesic_far(wrist_v, region)
    # fingertips: geodesic extremities from the wrist, at least 2.5 cm apart (probe_tips.py shows them).
    # The thumb is shorter than the claws: it is the extremity farthest toward the body and forward (the hands hang
    # palm in, thumb forward); the four fingers are the four farthest other extremities, ordered front to back
    # (index -> pinky).
    cands = []
    for i, d in dist.items():
        if d < 0.04:
            continue
        near = [j[1] for j in body.kd.find_range(body.verts[i], 0.02) if j[1] in dist]
        if all(dist[j] <= d for j in near):
            cands.append(i)
    cands.sort(key=lambda i: -dist[i])
    tips = []
    for i in cands:
        if all((body.verts[i] - body.verts[j]).length > 0.025 for j in tips):
            tips.append(i)
    tips = tips[:10]
    for n in R:
        if n.endswith("_" + s) and n.split("_")[0] in ("thumb", "index", "middle", "ring", "pinky"):
            P[n] = mapped(n)
    assign = {}
    if len(tips) >= 5:
        medial = 1.0 if s == "r" else -1.0
        thumb_dir = Vector((medial, -1.0, 0.0)).normalized()
        th = max(tips, key=lambda t: (body.verts[t] - hand).dot(thumb_dir))
        rest = [t for t in tips if t != th and (body.verts[t] - body.verts[th]).length > 0.04][:4]
        rest.sort(key=lambda t: body.verts[t].y)
        assign = dict(zip(("thumb", "index", "middle", "ring", "pinky"), [th] + rest))
    log.append("hand_%s: %d candidates, tips %s" % (s, len(cands), {f: F.fmt(body.verts[t]) for f, t in assign.items()}))
    if len(assign) == 5:
        # Manny's hand layout re-mapped on the real hand: frame from the wrist toward the four fingertips, rolled by
        # the index -> pinky line (the cursed hand bends forward at the wrist: the forearm axis put the knuckles
        # behind it)
        def frame(fwd, lat):
            x = fwd.normalized()
            y = (lat - x * lat.dot(x)).normalized()
            from mathutils import Matrix as M_
            return M_((x, y, x.cross(y))).transposed()
        tipM = {f: R["%s_03_%s" % (f, s)] + (R["%s_03_%s" % (f, s)] - R["%s_02_%s" % (f, s)]) * 0.8
                for f in ("index", "middle", "ring", "pinky")}
        tipO = {f: body.verts[assign[f]] for f in ("index", "middle", "ring", "pinky")}
        mM = sum(tipM.values(), Vector()) / 4
        mO = sum(tipO.values(), Vector()) / 4
        fM = frame(mM - R["hand_" + s], tipM["pinky"] - tipM["index"])
        fO = frame(mO - hand, tipO["pinky"] - tipO["index"])
        rot = fO @ fM.transposed()
        k2 = (mO - hand).length / (mM - R["hand_" + s]).length
        for n in R:
            if n.endswith("_" + s) and n.split("_")[0] in ("thumb", "index", "middle", "ring", "pinky"):
                P[n] = hand + rot @ ((R[n] - R["hand_" + s]) * k2)
        log.append("hand_%s: frame from the fingertips, scale %.2f (forearm-based %.2f)" % (s, k2, k))
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        chain = ["%s_0%d_%s" % (f, k_, s) for k_ in (1, 2, 3)]
        if f not in assign:
            log.append("%s_%s: no tip, Manny layout kept" % (f, s)); continue
        tip = assign[f]
        # knuckle: centre of the volume around the mapped joint
        def centre(p, r):
            near = [body.verts[j[1]] for j in body.kd.find_range(p, r)]
            return sum(near, Vector()) / len(near) if near else p
        knuckle = centre(P[chain[0]], 0.015)
        kv = min(region, key=lambda i: (body.verts[i] - knuckle).length)
        dk, prev = body.geodesic_far(kv, region)
        if tip not in dk:
            log.append("%s_%s: tip not reachable" % (f, s)); continue
        path = [tip]
        while path[-1] != kv:
            path.append(prev[path[-1]])
        path.reverse()
        pts = [knuckle] + [centre(body.verts[i], 0.008) for i in path[1:]]
        cum = [0.0]
        for a_, b_ in zip(pts, pts[1:]):
            cum.append(cum[-1] + (b_ - a_).length)
        L1 = (R[chain[1]] - R[chain[0]]).length
        L2 = (R[chain[2]] - R[chain[1]]).length
        L3 = L2 * 0.8  # distal phalanx (Manny's leaf bone length is not meaningful after the FBX import)
        tot = L1 + L2 + L3
        def at(frac):
            t = frac * cum[-1]
            for i in range(1, len(cum)):
                if cum[i] >= t:
                    w = (t - cum[i - 1]) / max(cum[i] - cum[i - 1], 1e-9)
                    return pts[i - 1].lerp(pts[i], w)
            return pts[-1]
        P[chain[0]] = knuckle
        P[chain[1]] = at(L1 / tot)
        P[chain[2]] = at((L1 + L2) / tot)
        P["_tip_" + chain[2]] = pts[-1]
        log.append("%s_%s: path %.3f m (manny %.3f), tip %s" % (f, s, cum[-1], tot * k, F.fmt(pts[-1])))
    log.append("hand_%s: %d tip candidates" % (s, len(tips)))

# twist bones along their segment at Manny's fraction
segs = {"upperarm_twist": ("upperarm", "lowerarm"), "lowerarm_twist": ("lowerarm", "hand"),
        "thigh_twist": ("thigh", "calf"), "calf_twist": ("calf", "foot")}
for n in R:
    for pre, (a, b) in segs.items():
        if n.startswith(pre):
            s = n[-1]
            A, B = R["%s_%s" % (a, s)], R["%s_%s" % (b, s)]
            f = (R[n] - A).dot(B - A) / (B - A).length_squared
            P[n] = P["%s_%s" % (a, s)].lerp(P["%s_%s" % (b, s)], f)
# ik bones
for n, src in (("ik_foot_l", "foot_l"), ("ik_foot_r", "foot_r"), ("ik_hand_l", "hand_l"), ("ik_hand_r", "hand_r"),
               ("ik_hand_gun", "hand_r")):
    if n in R:
        P[n] = P[src].copy()
for n in ("ik_foot_root", "ik_hand_root", "root"):
    if n in R:
        P[n] = P_root.copy()
# anything left: follows its nearest fitted ancestor
for b in bones:
    if b.name in P:
        continue
    a = b.parent
    while a and a.name not in P:
        a = a.parent
    P[b.name] = (P[a.name] + (R[b.name] - R[a.name])) if a else R[b.name].copy()
    log.append("%s: follows %s" % (b.name, a.name if a else "-"))

for line in log:
    print("S4", line)
missing = [b.name for b in bones if b.name not in P]
print("S4 fitted %d / %d bones, missing %s" % (len([b for b in bones if b.name in P]), len(bones), missing))
with open(os.path.join(out, "joints.json"), "w") as fh:
    json.dump({k: list(v) for k, v in P.items()}, fh, indent=1)

# render: joints as small spheres over the x-ray body, bones as thin rods (one colour per finger)
COL = {"thumb": (1, 0.1, 0.1, 1), "index": (1, 0.6, 0.0, 1), "middle": (1, 1, 0.1, 1), "ring": (0.1, 0.9, 0.2, 1),
       "pinky": (0.2, 0.4, 1, 1)}
mats = {}
def mat_for(name):
    key = next((f for f in COL if name.startswith(f) or name.startswith("_tip_" + f)), "other")
    if key not in mats:
        m = bpy.data.materials.new("J_" + key)
        m.diffuse_color = COL.get(key, (0.9, 0.1, 0.6, 1))
        mats[key] = m
    return mats[key]
for k, v in P.items():
    bpy.ops.mesh.primitive_ico_sphere_add(radius=0.004 if ("_0" in k or "tip" in k) else 0.012, location=v)
    bpy.context.object.data.materials.append(mat_for(k))
def rod(a, b, m, r=0.002):
    d = b - a
    if d.length < 1e-4:
        return
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=d.length, location=(a + b) / 2,
                                        rotation=d.to_track_quat("Z", "Y").to_euler())
    bpy.context.object.data.materials.append(m)
for b in ref.data.bones:
    if b.parent and b.name in P and b.parent.name in P and not b.name.startswith("ik_"):
        rod(P[b.parent.name], P[b.name], mat_for(b.name), 0.0015 if "_0" in b.name else 0.004)
for k in [k for k in P if k.startswith("_tip_")]:
    rod(P[k[5:]], P[k], mat_for(k[5:]), 0.0015)
bpy.data.objects.remove(ref)
sc = bpy.context.scene
cam = C.setup_camera(900)
sc.display.shading.color_type = "MATERIAL"
sc.display.shading.show_xray = True
sc.display.shading.xray_alpha = 0.3
C.shoot(cam, [mesh], os.path.join(out, "fit_front.png"), 0)
C.shoot(cam, [mesh], os.path.join(out, "fit_left.png"), 90)
for s in ("r", "l"):
    c = P["hand_" + s].lerp(P["middle_02_" + s], 0.5)
    for yaw, tag in ((0, "front"), (90, "left"), (180, "back"), (270, "right")):
        C.shoot(cam, [mesh], os.path.join(out, "fit_hand_%s_%s.png" % (s, tag)), yaw, center=c, size=0.3)
c = P["foot_r"].lerp(P["ball_r"], 0.5)
C.shoot(cam, [mesh], os.path.join(out, "fit_foot_r.png"), 270, center=c, size=0.35)
print("S4 done")
