"""Guard deaths (designer, 2026-11-11): seven Mixamo deaths replace the Manny ones, one picked at random at each death.
Editor tooling only. Re-runnable.
  - imports SourceArt/Animation/Mixamo/Converted/<clip>.UE.fbx onto SK_Mannequin as
    /Game/DarkTouch/Animation/Enemy/Guard/A_Guard_Death_01..07 (root motion kept: a body thrown back lands farther)
  - logs, per clip: length, head height at the end (lying on the ground or not) and how far the body travels
  - BP_DTEnemy_Guard.DeathAnimations = the seven clips
usage: run_ue_python.ps1 -Script make_guard_deaths.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

CONVERTED = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted"
ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Guard"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard"
CLIPS = ["SwordAndShieldDeath_01", "SwordAndShieldDeath_02", "StandingReactDeathForward", "FlyingBackDeath",
         "StandingDeathBackward01", "StandingDeathForward02", "FallingBackDeath"]
EAL = unreal.EditorAssetLibrary
L.use_legacy_fbx()
W = unreal.AnimPoseSpaces.WORLD
opts = unreal.AnimPoseEvaluationOptions()

deaths = []
for i, clip in enumerate(CLIPS, start=1):
    name = "A_Guard_Death_%02d" % i
    L.import_fbx_animation("%s/%s.UE.fbx" % (CONVERTED, clip), ANIM_DIR, name, L.MANNY_SKELETON)
    anim = L.load_asset(ANIM_DIR + "/" + name)
    anim.set_editor_property("enable_root_motion", False)
    anim.set_editor_property("force_root_lock", False)
    EAL.save_loaded_asset(anim, False)
    length = anim.get_play_length()
    start = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, opts)
    end = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length, opts)
    head = unreal.AnimPoseExtensions.get_bone_pose(end, "head", W).translation
    p0 = unreal.AnimPoseExtensions.get_bone_pose(start, "pelvis", W).translation
    p1 = unreal.AnimPoseExtensions.get_bone_pose(end, "pelvis", W).translation
    travel = ((p1.x - p0.x) ** 2 + (p1.y - p0.y) ** 2) ** 0.5
    L.log("DEATH %s (%s) length %.2f s, head ends at %.0f cm, body travels %.0f cm" % (name, clip, length, head.z, travel))
    deaths.append(anim)

bp = L.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("DeathAnimations", deaths)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BP DeathAnimations %s" % [a.get_name() for a in cdo.get_editor_property("DeathAnimations")])
L.log("DONE make_guard_deaths")
