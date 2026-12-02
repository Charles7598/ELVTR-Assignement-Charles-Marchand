"""Player shows the AccuRIG Hero (designer, 2026-11-02). Editor tooling only.
BP_DTPlayerCharacter: BodyMesh = SKM_Manny_Simple (runs the animation, hidden), VisualBodyMesh = SKM_Hero_AR,
VisualRetargeter = RTG_Manny_to_Hero. Prints the previous values first (to restore them).
usage: run_ue_python.ps1 -Script set_player_hero_ar.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

bp = unreal.load_asset("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter")
cdo = unreal.get_default_object(bp.generated_class())
name = lambda o: o.get_path_name() if o else None
L.log("BEFORE BodyMesh %s VisualBodyMesh %s VisualRetargeter %s" % (
    name(cdo.get_editor_property("BodyMesh")), name(cdo.get_editor_property("VisualBodyMesh")),
    name(cdo.get_editor_property("VisualRetargeter"))))
cdo.set_editor_property("BodyMesh", L.load_asset(L.MANNY_MESH))
cdo.set_editor_property("VisualBodyMesh", L.load_asset("/Game/DarkTouch/Characters/Hero/SKM_Hero_AR"))
cdo.set_editor_property("VisualRetargeter", L.load_asset("/Game/DarkTouch/Characters/Hero/RTG_Manny_to_Hero"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
L.log("AFTER BodyMesh %s VisualBodyMesh %s VisualRetargeter %s" % (
    name(cdo.get_editor_property("BodyMesh")), name(cdo.get_editor_property("VisualBodyMesh")),
    name(cdo.get_editor_property("VisualRetargeter"))))
