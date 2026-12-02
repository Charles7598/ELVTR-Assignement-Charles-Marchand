"""Fixes converted (Mixamo) clips on the UE5 Mannequin skeleton: arm twist spread over the twist bones, calmer fingers.
Editor tooling only (designer, 2026-11-02: "the elbow twisting and the fingers going wild" on the Deathbolt cast).
  - Mixamo has no twist bones: the converter leaves the whole forearm / upper-arm roll on lowerarm_r / upperarm_r and
    hand_r, so the skin twists like a candy wrapper (A_Player_Cast_OneHand_Attack_01: upper arm 105 deg, hand 60 deg).
    Epic clips spread it with a post-process anim blueprint, which this project does not have. Here the twist bones get
    their share in the data: an upper-arm twist bone at fraction f of the upper arm keeps f of the upper arm's roll,
    a forearm twist bone at fraction f of the forearm takes f of the hand's roll
  - fingers: rotation blended FINGER_KEEP of the way from the reference pose (the clip's finger curls are 2x those of
    the Epic clips, very visible on the Hero's claws)
  - a clip is processed once (asset tag DT_ArmTwistFixed), so running it again changes nothing
usage: run_ue_python.ps1 -Script fix_arm_twist.py -ScriptArgs "<anim path> [...]"   (editor closed)"""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

FINGER_KEEP = 0.5
TAG = "DT_ArmTwistFixed"
FINGERS = ("thumb", "index", "middle", "ring", "pinky")


def qx(deg):
    a = math.radians(deg) / 2
    return unreal.Quat(math.sin(a), 0.0, 0.0, math.cos(a))


def twist_x(q):
    """Roll around the local X axis (the bone axis on the UE5 Mannequin), in degrees, in (-180, 180]."""
    t = math.degrees(2 * math.atan2(q.x, q.w))
    return (t + 180) % 360 - 180


def nlerp(a, b, k):
    if a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0:
        b = unreal.Quat(-b.x, -b.y, -b.z, -b.w)
    q = unreal.Quat(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k)
    n = math.sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w)
    return unreal.Quat(q.x / n, q.y / n, q.z / n, q.w / n)


lib = unreal.AnimationLibrary
for path in [a for a in sys.argv[1:] if a.startswith("/Game/")]:
    anim = L.load_asset(path)
    if anim is None:
        continue
    if unreal.EditorAssetLibrary.get_metadata_tag(anim, TAG):
        L.log("TWIST skip (already fixed) " + path); continue
    ref = unreal.AnimPoseExtensions.get_reference_pose(anim.get_skeleton())
    rl = lambda b: unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.LOCAL)
    n = lib.get_num_frames(anim) + 1
    tracks = {str(b): [lib.get_bone_pose_for_frame(anim, b, f, False) for f in range(n)]
              for b in lib.get_animation_track_names(anim)}
    changed = {}
    added = []
    for side in ("l", "r"):
        up, low, hand = "upperarm_" + side, "lowerarm_" + side, "hand_" + side
        up_len, low_len = rl(low).translation.length(), rl(hand).translation.length()
        for k in (1, 2):
            for parent, child_len, driver, sign in ((up, up_len, up, -1), (low, low_len, hand, 1)):
                tb = "%s_twist_0%d_%s" % (parent.rsplit("_", 1)[0], k, side)
                if driver not in tracks:
                    continue
                if tb not in tracks:  # no key in the clip: the bone sits at its reference pose
                    tracks[tb] = [rl(tb)] * n
                    added.append(tb)
                f = min(1.0, rl(tb).translation.length() / max(child_len, 1e-3))
                share = (1.0 - f) if sign < 0 else f
                rq = rl(tb).rotation; rd = rl(driver).rotation
                rot = []
                for t in tracks[driver]:
                    roll = twist_x(rd.inversed() * t.rotation)
                    rot.append(rq * qx(sign * roll * share))
                changed[tb] = rot
                L.log("TWIST %s %s: f=%.2f share %.2f of %s roll" % (path.split("/")[-1], tb, f, share, driver))
    for b in tracks:
        if b.startswith(FINGERS):
            r0 = rl(b).rotation
            changed[b] = [nlerp(r0, t.rotation, FINGER_KEEP) for t in tracks[b]]
    ctrl = anim.controller
    ctrl.open_bracket("arm twist fix", False)
    for b in added:
        ctrl.add_bone_curve(b, False)
    for b, rot in changed.items():
        trs = tracks[b]
        ctrl.set_bone_track_keys(b, [t.translation for t in trs], rot, [t.scale3d for t in trs], False)
    ctrl.close_bracket(False)
    unreal.EditorAssetLibrary.set_metadata_tag(anim, TAG, "twist bones + fingers x%.2f" % FINGER_KEEP)
    unreal.EditorAssetLibrary.save_loaded_asset(anim, False)
    L.log("TWIST fixed %s (%d tracks)" % (path, len(changed)))
