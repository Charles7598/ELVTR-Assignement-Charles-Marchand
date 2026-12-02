"""HUD layout tool, v1 (designer 2026-11-08). Editor tooling only.
Creates /Game/DarkTouch/UI/DA_HUDLayout (the class defaults are the validated places and text sizes) and sets it on WBP_HUD.
usage: run_ue_python.ps1 -Script <full path>   (editor closed)"""
import unreal

ASSET_DIR = "/Game/DarkTouch/UI"
ASSET_NAME = "DA_HUDLayout"
ASSET = ASSET_DIR + "/" + ASSET_NAME
HUD = ASSET_DIR + "/Widgets/WBP_HUD"
EAL = unreal.EditorAssetLibrary

if EAL.does_asset_exist(ASSET):
    layout = unreal.load_asset(ASSET)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.DTHUDLayout)
    layout = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ASSET_NAME, ASSET_DIR, unreal.DTHUDLayout, factory)
if layout is None:
    raise RuntimeError("could not create " + ASSET)
EAL.save_loaded_asset(layout, False)

bp = unreal.load_asset(HUD)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("hud_layout", layout)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
unreal.log("PY_HUD layout set: %s" % unreal.get_default_object(bp.generated_class()).get_editor_property("hud_layout"))
