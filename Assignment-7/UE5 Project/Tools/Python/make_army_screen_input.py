"""T opens / closes the army screen (designer 2026-11-16, W2-UI-06 proposal B). Editor tooling only, safe to run twice.
Creates /Game/DarkTouch/Input/IA_ToggleArmyScreen and adds it, bound to T, to DA_InputConfig.
usage: run_ue_python.ps1 -Script make_army_screen_input.py   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
TEMPLATE = "/Game/DarkTouch/Input/IA_ToggleCursor"
ACTION = "/Game/DarkTouch/Input/IA_ToggleArmyScreen"
CONFIG = "/Game/DarkTouch/Data/DA_InputConfig"
MAPPING = "ToggleArmyScreen"

config = unreal.load_asset(CONFIG)
bindings = list(config.get_editor_property("bindings"))
taken = [str(b.get_editor_property("mapping_name")) for b in bindings
         if str(b.get_editor_property("key").get_editor_property("key_name")) == "T" and str(b.get_editor_property("mapping_name")) != MAPPING]
if taken:
    raise RuntimeError("PY_FAIL T is already bound to %s" % taken)

if not EAL.does_asset_exist(ACTION):
    if EAL.duplicate_asset(TEMPLATE, ACTION) is None:
        raise RuntimeError("could not create " + ACTION)
action = unreal.load_asset(ACTION)
config.set_editor_property("toggle_army_screen_action", action)
if not any(str(b.get_editor_property("mapping_name")) == MAPPING for b in bindings):
    key = unreal.Key()
    key.set_editor_property("key_name", "T")
    binding = unreal.DTKeyBinding()
    binding.set_editor_property("mapping_name", MAPPING)
    binding.set_editor_property("action", action)
    binding.set_editor_property("key", key)
    binding.set_editor_property("physical_position", False)
    binding.set_editor_property("display_name", unreal.Text("Army screen"))
    bindings.append(binding)
    config.set_editor_property("bindings", bindings)
if not (EAL.save_loaded_asset(action, False) and EAL.save_loaded_asset(config, False)):
    raise RuntimeError("save failed")
unreal.log("PY_DONE army screen on T, bindings=%d" % len(bindings))
