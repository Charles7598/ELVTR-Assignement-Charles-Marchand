"""Reads (and with "reset" undoes) the retarget-pose rotation that auto-align put on a character's spine, neck and head.
A bull's neck leans forward; aligned to Manny's upright neck, the head looks up and the muzzle stretches (Tank,
designer 2026-11-12). Editor tooling only.
usage: run_ue_python.ps1 -Script rtg_neck_check.py -ScriptArgs "<Name> [reset]"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

NAME = sys.argv[1]
RESET = len(sys.argv) > 2 and sys.argv[2] == "reset"
BONES = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head"]
rtg = L.load_asset("/Game/DarkTouch/Characters/%s/RTG_Manny_to_%s" % (NAME, NAME))
ctl = unreal.IKRetargeterController.get_controller(rtg)
T = unreal.RetargetSourceOrTarget.TARGET
pose_name = ctl.get_current_retarget_pose_name(T)


def show(when):
    for b in BONES:
        try:
            q = ctl.get_rotation_offset_for_retarget_pose_bone(b, T)
        except Exception as e:
            L.log("NECK %s %s: %s" % (when, b, e)); continue
        r = q.rotator()
        L.log("NECK %s %-9s roll %6.1f pitch %6.1f yaw %6.1f" % (when, b, r.roll, r.pitch, r.yaw))


L.log("NECK pose %s" % pose_name)
show("BEFORE")
if RESET:
    ctl.reset_retarget_pose(pose_name, [b for b in BONES if b.startswith(("neck", "head"))], T)
    show("AFTER")
    unreal.EditorAssetLibrary.save_loaded_asset(rtg, False)
L.log("DONE rtg_neck_check")
