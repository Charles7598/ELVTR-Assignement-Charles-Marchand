"""RTG_Manny_to_Hero: sets the Hero's (target) retarget pose. Editor tooling only.
  reset : the Hero's own reference pose (AccuRIG bind pose)
  align : auto-align every Hero bone to Manny's retarget pose
Prints the pelvis/spine/neck rotation offsets of the target retarget pose.
usage: run_ue_python.ps1 -Script hero_rtg_pose.py -ScriptArgs "reset|align"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

mode = sys.argv[1]
rtg = L.load_asset("/Game/DarkTouch/Characters/Hero/RTG_Manny_to_Hero")
ctl = unreal.IKRetargeterController.get_controller(rtg)
T = unreal.RetargetSourceOrTarget.TARGET
pose = ctl.get_current_retarget_pose_name(T)
ctl.reset_retarget_pose(pose, [], T)
if mode == "align":
    ctl.auto_align_all_bones(T)
for b in ("pelvis", "spine_01", "spine_03", "spine_05", "neck_01", "head", "upperarm_l", "upperarm_r", "thigh_l"):
    r = ctl.get_rotation_offset_for_retarget_pose_bone(b, T).rotator()
    L.log("RTGPOSE %s %s: roll %.1f pitch %.1f yaw %.1f" % (mode, b, r.roll, r.pitch, r.yaw))
L.log("RTGPOSE root offset %s" % ctl.get_root_offset_in_retarget_pose(T))
unreal.EditorAssetLibrary.save_loaded_asset(rtg, False)
