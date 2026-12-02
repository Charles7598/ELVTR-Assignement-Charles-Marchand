"""Right click shows / hides the mouse cursor (designer 2026-11-08). Editor tooling only, safe to run twice.
Creates /Game/DarkTouch/Input/IA_ToggleCursor and adds it, bound to the right mouse button, to DA_InputConfig.
usage: run_ue_python.ps1 -Script make_toggle_cursor_input.py   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
TEMPLATE = "/Game/DarkTouch/Input/IA_ToggleAimMode"
ACTION = "/Game/DarkTouch/Input/IA_ToggleCursor"
CONFIG = "/Game/DarkTouch/Data/DA_InputConfig"
MAPPING = "ToggleCursor"

if not EAL.does_asset_exist(ACTION):
    if EAL.duplicate_asset(TEMPLATE, ACTION) is None:
        raise RuntimeError("could not create " + ACTION)
action = unreal.load_asset(ACTION)
config = unreal.load_asset(CONFIG)
if action is None or config is None:
    raise RuntimeError("missing IA_ToggleCursor or DA_InputConfig")

config.set_editor_property("toggle_cursor_action", action)
bindings = list(config.get_editor_property("bindings"))
if not any(str(b.get_editor_property("mapping_name")) == MAPPING for b in bindings):
    key = unreal.Key()
    key.set_editor_property("key_name", "RightMouseButton")
    binding = unreal.DTKeyBinding()
    binding.set_editor_property("mapping_name", MAPPING)
    binding.set_editor_property("action", action)
    binding.set_editor_property("key", key)
    binding.set_editor_property("physical_position", False)
    binding.set_editor_property("display_name", unreal.Text("Toggle Cursor"))
    bindings.append(binding)
    config.set_editor_property("bindings", bindings)

if not (EAL.save_loaded_asset(action, False) and EAL.save_loaded_asset(config, False)):
    raise RuntimeError("save failed")
unreal.log("TOGGLE_CURSOR_OK bindings=%d" % len(bindings))
