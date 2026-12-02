"""Training dummies wear the Guard's skin (SKM_Guard_AR) frozen in a T-pose (designer, 2026-11-16).
Sets BP_DTTrainingDummy's TPoseMesh; ADTTrainingDummy raises the arms level in C++.
Run headless (editor closed): powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script set_dummy_tpose.py"""
import unreal

DUMMY_BP = "/Game/DarkTouch/Blueprints/BP_DTTrainingDummy"
bp = unreal.load_asset(DUMMY_BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("t_pose_mesh", unreal.load_asset("/Game/DarkTouch/Characters/Guard/SKM_Guard_AR"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
saved = unreal.EditorAssetLibrary.save_asset(DUMMY_BP, only_if_is_dirty=False)
unreal.log("PY_DONE dummy T-pose mesh = %s, saved=%s" % (cdo.get_editor_property("t_pose_mesh"), saved))
