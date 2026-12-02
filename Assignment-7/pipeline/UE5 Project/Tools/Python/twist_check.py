"""Arm deformation check in animations (editor tooling only): for each arm bone, the rotation away from its reference
pose (relative to its parent), and its length / scale compared to the reference (1.00 = unchanged).
usage: run_ue_python.ps1 -Script twist_check.py"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ANIMS = ["/Game/DarkTouch/Animation/Player/Locomotion/A_Player_Fall_Loop",
         "/Game/DarkTouch/Animation/Player/Locomotion/A_Player_Jump_Start_Stand_Lfoot",
         "/Game/DarkTouch/Animation/Player/Locomotion/A_Player_Idle",
         "/Game/DarkTouch/Animation/Player/Locomotion/A_Player_Run_F",
         "/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Fall_Loop"]
BONES = ["clavicle_l", "upperarm_l", "upperarm_twist_01_l", "lowerarm_l", "lowerarm_twist_02_l", "hand_l",
         "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r"]

opts = unreal.AnimPoseEvaluationOptions()
opts.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
for path in ANIMS:
    anim = unreal.load_asset(path)
    if not anim:
        L.log("ARM missing " + path); continue
    ref = unreal.AnimPoseExtensions.get_reference_pose(anim.get_skeleton())
    worst = []
    for k in range(5):
        t = anim.get_play_length() * k / 4.0
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)
        for b in BONES:
            loc = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.LOCAL)
            rl = unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.LOCAL)
            ln, lr = loc.translation.length(), rl.translation.length()
            ratio = ln / lr if lr > 1e-3 else 1.0
            sc = loc.scale3d
            r = (rl.rotation.inversed() * loc.rotation).rotator()
            worst.append((abs(ratio - 1.0) + abs(sc.x - 1) + abs(sc.y - 1) + abs(sc.z - 1),
                          "%s@%.2f len x%.2f scale(%.2f,%.2f,%.2f) rot(r%.0f p%.0f y%.0f)" % (b, t, ratio, sc.x, sc.y, sc.z, r.roll, r.pitch, r.yaw)))
    worst.sort(key=lambda w: -w[0])
    L.log("ARM %s worst: %s" % (path.split("/")[-1], " | ".join(w[1] for w in worst[:6])))
