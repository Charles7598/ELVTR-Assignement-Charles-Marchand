"""RTG_Manny_to_Hero: sets the pelvis and root bones of the Pelvis Motion and Root Motion ops (they are left empty when
the retargeter is created from Python, and an empty source pelvis drops the pelvis rotation: the Hero leaned forward
35 deg in the fall). Editor tooling only. Also called by make_hero_ar.py.
usage: run_ue_python.ps1 -Script hero_rtg_bones.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L


def set_bones(rtg):
    ctl = unreal.IKRetargeterController.get_controller(rtg)
    for i in range(ctl.get_num_retarget_ops()):
        oc = ctl.get_op_controller(i)
        if isinstance(oc, unreal.IKRetargetPelvisMotionController):
            oc.set_source_pelvis_bone("pelvis")
            oc.set_target_pelvis_bone("pelvis")
            L.log("RTGBONES pelvis op: source %s target %s" % (oc.get_source_pelvis_bone(), oc.get_target_pelvis_bone()))
        elif isinstance(oc, unreal.IKRetargetRootMotionController):
            oc.set_source_root_bone("root")
            oc.set_target_root_bone("root")
            oc.set_target_pelvis_bone("pelvis")
            L.log("RTGBONES root op: source %s target %s pelvis %s" % (oc.get_source_root_bone(), oc.get_target_root_bone(), oc.get_target_pelvis_bone()))
    unreal.EditorAssetLibrary.save_loaded_asset(rtg, False)


if __name__ == "__main__":
    set_bones(L.load_asset("/Game/DarkTouch/Characters/Hero/RTG_Manny_to_Hero"))
