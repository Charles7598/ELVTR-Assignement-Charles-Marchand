"""Left click launches a spell placed on the ground (designer 2026-11-09, W2-GP-25). Editor tooling only, safe to run twice.
Creates /Game/DarkTouch/Input/IA_ConfirmPlacement and adds it, bound to the left mouse button, to DA_InputConfig.
usage: run_ue_python.ps1 -Script <full path>   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
TEMPLATE = "/Game/DarkTouch/Input/IA_ToggleAimMode"
ACTION = "/Game/DarkTouch/Input/IA_ConfirmPlacement"
CONFIG = "/Game/DarkTouch/Data/DA_InputConfig"
MAPPING = "ConfirmPlacement"

if not EAL.does_asset_exist(ACTION):
    if EAL.duplicate_asset(TEMPLATE, ACTION) is None:
        raise RuntimeError("PY_FAIL could not create " + ACTION)
action = unreal.load_asset(ACTION)
config = unreal.load_asset(CONFIG)
if action is None or config is None:
    raise RuntimeError("PY_FAIL missing IA_ConfirmPlacement or DA_InputConfig")

config.set_editor_property("confirm_placement_action", action)
bindings = list(config.get_editor_property("bindings"))
if not any(str(b.get_editor_property("mapping_name")) == MAPPING for b in bindings):
    key = unreal.Key()
    key.set_editor_property("key_name", "LeftMouseButton")
    binding = unreal.DTKeyBinding()
    binding.set_editor_property("mapping_name", MAPPING)
    binding.set_editor_property("action", action)
    binding.set_editor_property("key", key)
    binding.set_editor_property("physical_position", False)
    binding.set_editor_property("display_name", unreal.Text("Launch Placed Spell"))
    bindings.append(binding)
    config.set_editor_property("bindings", bindings)

if not (EAL.save_loaded_asset(action, False) and EAL.save_loaded_asset(config, False)):
    raise RuntimeError("PY_FAIL save failed")
unreal.log("PY_DONE confirm placement, bindings=%d" % len(bindings))
