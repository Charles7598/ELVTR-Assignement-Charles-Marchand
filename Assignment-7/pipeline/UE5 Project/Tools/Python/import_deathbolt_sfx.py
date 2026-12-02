"""Imports the placeholder Deathbolt impact sound (Tools/Blender/vfx/make_deathbolt_sfx.py) as
/Game/DarkTouch/VFX/Deathbolt/SFX_Deathbolt_Impact. Editor tooling only. Creates a new asset only, so it can run
while the editor is open. usage: run_ue_python.ps1 -Script import_deathbolt_sfx.py"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

task = unreal.AssetImportTask()
task.set_editor_property("filename", "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/VFX/Deathbolt/SFX_Deathbolt_Impact.wav")
task.set_editor_property("destination_path", "/Game/DarkTouch/VFX/Deathbolt")
task.set_editor_property("destination_name", "SFX_Deathbolt_Impact")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
snd = unreal.load_asset("/Game/DarkTouch/VFX/Deathbolt/SFX_Deathbolt_Impact")
if snd is None:
    raise RuntimeError("sound import failed")
unreal.EditorAssetLibrary.save_loaded_asset(snd, False)
L.log("SFX %s %.2f s" % (snd.get_path_name(), snd.get_editor_property("duration")))
