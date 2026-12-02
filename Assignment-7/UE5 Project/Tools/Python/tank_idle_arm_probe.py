"""Reads the left arm of A_Tank_Idle (component space, Manny skeleton): shoulder, elbow, wrist per frame. Probe for
lowering the Tank's shield in its idle (designer, 2026-11-12). Editor tooling only.
usage: run_ue_python.ps1 -Script tank_idle_arm_probe.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

anim = L.load_asset(sys.argv[1] if len(sys.argv) > 1 else "/Game/DarkTouch/Animation/Enemy/Tank/A_Tank_Idle")
opts = unreal.AnimPoseEvaluationOptions()
W = unreal.AnimPoseSpaces.WORLD
n = unreal.AnimationLibrary.get_num_frames(anim)
L.log("PROBE frames %d length %.2f" % (n, anim.get_play_length()))
for f in (0, n // 4, n // 2, 3 * n // 4):
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, anim.get_play_length() * f / max(1, n), opts)
    p = {b: unreal.AnimPoseExtensions.get_bone_pose(pose, b, W).translation for b in
         ("pelvis", "spine_05", "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "hand_r")}
    L.log("PROBE f%-3d " % f + " ".join("%s(%.0f,%.0f,%.0f)" % (b, v.x, v.y, v.z) for b, v in p.items()))
