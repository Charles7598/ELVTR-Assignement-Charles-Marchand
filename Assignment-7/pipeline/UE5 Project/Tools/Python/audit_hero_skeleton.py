"""Hero skeleton audit (designer, W1-ANIM-55, 2026-11-02: "are we sure we have the same structure and dimensions as the
Unreal mannequin?"). Editor tooling only.
  1. bind pose of each mesh vs SKM_Manny_Simple: per bone, local offset length ratio and rotation difference
     (an animation on the shared skeleton moves bones with Manny's offsets unless translation retargeting says otherwise)
  2. translation retargeting mode of the shared skeleton's bones
  3. each player animation: root / pelvis travel, bone scales, extreme values
usage: run_ue_python.ps1 -Script audit_hero_skeleton.py"""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

MESHES = ["/Game/DarkTouch/Characters/SKM_Hero", "/Game/DarkTouch/Characters/SKM_Guard"]
ANIM_DIR = "/Game/DarkTouch/Animation/Player"


def bone_pose(mesh, bone):
    """Bind pose of a bone in a mesh, local (relative to its parent), from a spawned component."""
    return mesh_ref[mesh.get_path_name()][bone]


def ref_pose(mesh):
    world = unreal.EditorLevelLibrary.get_editor_world()
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, -100000))
    comp = actor.skeletal_mesh_component
    comp.set_skeletal_mesh_asset(mesh)
    names = [str(n) for n in comp.get_all_socket_names() if comp.get_bone_index(n) >= 0]
    out = {}
    for n in names:
        parent = str(comp.get_parent_bone(n))
        cs = comp.get_socket_transform(n, unreal.RelativeTransformSpace.RTS_COMPONENT)
        if parent and parent != "None":
            ps = comp.get_socket_transform(parent, unreal.RelativeTransformSpace.RTS_COMPONENT)
            local = cs.multiply(ps.inverse())  # cs * inv(ps)
        else:
            local = cs
        out[n] = (parent, local, cs)
    actor.destroy_actor()
    return out


manny = unreal.load_asset(L.MANNY_MESH)
ref_m = ref_pose(manny)
L.log("AUDIT Manny bones=%d" % len(ref_m))
for path in MESHES:
    mesh = unreal.load_asset(path)
    if not mesh:
        L.log("AUDIT missing " + path); continue
    ref = ref_pose(mesh)
    only_m = sorted(set(ref_m) - set(ref)); only_h = sorted(set(ref) - set(ref_m))
    parents = [b for b in ref if b in ref_m and ref[b][0] != ref_m[b][0]]
    rows = []
    for b, (p, loc, cs) in ref.items():
        if b not in ref_m:
            continue
        lm = ref_m[b][1]
        a, c = loc.translation.length(), lm.translation.length()
        ratio = a / c if c > 0.5 else 1.0
        q = lm.rotation.inversed() * loc.rotation
        ang = math.degrees(2 * math.acos(min(1.0, abs(q.w))))
        dpos = (cs.translation - ref_m[b][2].translation).length()
        rows.append((abs(ratio - 1) * 100 + ang, b, ratio, ang, dpos, a, c))
    rows.sort(reverse=True)
    h_head = ref.get("head", (None, None, None))[2]; m_head = ref_m["head"][2]
    L.log("AUDIT %s bones=%d missing_vs_manny=%s extra=%s parent_diff=%s head_z=%.1f (manny %.1f)" % (
        path.split("/")[-1], len(ref), only_m[:12], only_h[:12], parents[:12],
        h_head.translation.z if h_head else -1, m_head.translation.z))
    for r in rows[:25]:
        L.log("AUDIT   %-22s len x%.2f (%.1f vs %.1f cm) rot %.0f deg  pos diff %.1f cm" % (r[1], r[2], r[5], r[6], r[3], r[4]))

skel = unreal.load_asset(L.MANNY_SKELETON)
try:
    modes = {}
    for b in ["root", "pelvis", "spine_01", "thigh_l", "calf_l", "foot_l", "upperarm_r", "lowerarm_r", "hand_r", "ik_foot_root"]:
        modes[b] = str(skel.get_bone_translation_retargeting_mode(b)) if hasattr(skel, "get_bone_translation_retargeting_mode") else "n/a"
    L.log("AUDIT retarget modes %s" % modes)
except Exception as e:
    L.log("AUDIT retarget modes ERR %s" % e)

ar = unreal.AssetRegistryHelpers.get_asset_registry(); ar.search_all_assets(True)
opts = unreal.AnimPoseEvaluationOptions()
opts.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
opts.set_editor_property("extract_root_motion", False)
for ad in sorted(ar.get_assets_by_path(ANIM_DIR, recursive=True), key=lambda a: str(a.asset_name)):
    if str(ad.asset_class_path.asset_name) != "AnimSequence":
        continue
    a = ad.get_asset(); ln = a.get_play_length()
    ref = unreal.AnimPoseExtensions.get_reference_pose(a.get_skeleton())
    worst_scale, worst_len, root_max = (0, ""), (0, ""), 0.0
    for k in range(9):
        t = ln * k / 8.0
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(a, min(t, max(ln - 1e-3, 0)), opts)
        for b in unreal.AnimPoseExtensions.get_bone_names(pose):
            loc = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.LOCAL)
            rl = unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.LOCAL)
            s = loc.scale3d; ds = max(abs(s.x - 1), abs(s.y - 1), abs(s.z - 1))
            if ds > worst_scale[0]:
                worst_scale = (ds, "%s@%.2f (%.2f,%.2f,%.2f)" % (b, t, s.x, s.y, s.z))
            lr = rl.translation.length()
            if lr > 1.0 and str(b) not in ("root", "pelvis") and not str(b).startswith("ik_"):
                d = abs(loc.translation.length() / lr - 1)
                if d > worst_len[0]:
                    worst_len = (d, "%s@%.2f x%.2f" % (b, t, loc.translation.length() / lr))
        r = unreal.AnimPoseExtensions.get_bone_pose(pose, "root", unreal.AnimPoseSpaces.WORLD).translation
        root_max = max(root_max, r.length())
    L.log("AUDIT ANIM %-40s len=%.2f rootmotion=%s root_max=%.0f cm worst_scale=%s worst_len=%s" % (
        str(ad.asset_name), ln, a.get_editor_property("enable_root_motion"), root_max, worst_scale[1] or "none",
        worst_len[1] or "none"))
