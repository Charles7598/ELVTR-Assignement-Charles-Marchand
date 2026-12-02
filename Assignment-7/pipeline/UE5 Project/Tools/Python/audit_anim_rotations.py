"""Per-bone rotation audit of animations (editor tooling only): for each bone of the right arm and hand, the largest
angle away from its reference pose over the clip, split into twist (around the bone axis, X for the UE5 Mannequin)
and swing. A converted clip whose fingers or forearm turn far more than in clean Epic clips is suspect.
usage: run_ue_python.ps1 -Script audit_anim_rotations.py -ScriptArgs "<anim path> [...]" """
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

BONES = ["clavicle_r", "upperarm_r", "upperarm_twist_01_r", "upperarm_twist_02_r", "lowerarm_r", "lowerarm_twist_01_r",
         "lowerarm_twist_02_r", "hand_r", "thumb_01_r", "thumb_02_r", "thumb_03_r", "index_metacarpal_r", "index_01_r",
         "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "ring_01_r", "ring_02_r", "ring_03_r",
         "pinky_01_r", "pinky_02_r", "pinky_03_r"]
opts = unreal.AnimPoseEvaluationOptions()
opts.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)


def twist_swing(q):
    """Twist angle around local X and swing angle, in degrees."""
    tw = math.degrees(2 * math.atan2(q.x, q.w))
    tw = (tw + 180) % 360 - 180
    total = math.degrees(2 * math.acos(min(1.0, abs(q.w))))
    swing = math.degrees(2 * math.acos(min(1.0, math.sqrt(q.w * q.w + q.x * q.x))))
    return tw, swing, total


for path in [a for a in sys.argv[1:] if a.startswith("/Game/")]:
    anim = unreal.load_asset(path)
    if not anim:
        L.log("ROT missing " + path); continue
    ref = unreal.AnimPoseExtensions.get_reference_pose(anim.get_skeleton())
    n = max(2, int(anim.get_play_length() * 15))
    worst = {b: (0.0, 0.0, 0.0, 0.0) for b in BONES}
    for k in range(n + 1):
        t = min(anim.get_play_length() * k / n, anim.get_play_length() - 1e-3)
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)
        for b in BONES:
            q = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.LOCAL).rotation
            r = unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.LOCAL).rotation
            tw, sw, tot = twist_swing(r.inversed() * q)
            if tot > worst[b][2]:
                worst[b] = (tw, sw, tot, t)
    L.log("ROT %s" % path.split("/")[-1])
    for b in BONES:
        tw, sw, tot, t = worst[b]
        L.log("ROT   %-22s max %5.0f deg (twist %5.0f, swing %4.0f) at %.2f s" % (b, tot, tw, sw, t))
