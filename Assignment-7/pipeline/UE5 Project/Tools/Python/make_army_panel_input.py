"""Tab shows / hides the army panel (designer 2026-11-16, W2-UI-06 proposal C). Editor tooling only, safe to run twice.
Creates /Game/DarkTouch/Input/IA_ToggleArmyPanel and adds it, bound to Tab, to DA_InputConfig.
usage: run_ue_python.ps1 -Script make_army_panel_input.py   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
TEMPLATE = "/Game/DarkTouch/Input/IA_ToggleCursor"
ACTION = "/Game/DarkTouch/Input/IA_ToggleArmyPanel"
CONFIG = "/Game/DarkTouch/Data/DA_InputConfig"
MAPPING = "ToggleArmyPanel"

config = unreal.load_asset(CONFIG)
bindings = list(config.get_editor_property("bindings"))
taken = [str(b.get_editor_property("mapping_name")) for b in bindings
         if str(b.get_editor_property("key").get_editor_property("key_name")) == "Tab" and str(b.get_editor_property("mapping_name")) != MAPPING]
if taken:
    raise RuntimeError("PY_FAIL Tab is already bound to %s" % taken)

if not EAL.does_asset_exist(ACTION):
    if EAL.duplicate_asset(TEMPLATE, ACTION) is None:
        raise RuntimeError("could not create " + ACTION)
action = unreal.load_asset(ACTION)
config.set_editor_property("toggle_army_panel_action", action)
if not any(str(b.get_editor_property("mapping_name")) == MAPPING for b in bindings):
    key = unreal.Key()
    key.set_editor_property("key_name", "Tab")
    binding = unreal.DTKeyBinding()
    binding.set_editor_property("mapping_name", MAPPING)
    binding.set_editor_property("action", action)
    binding.set_editor_property("key", key)
    binding.set_editor_property("physical_position", False)
    binding.set_editor_property("display_name", unreal.Text("Army"))
    bindings.append(binding)
    config.set_editor_property("bindings", bindings)
if not (EAL.save_loaded_asset(action, False) and EAL.save_loaded_asset(config, False)):
    raise RuntimeError("save failed")
unreal.log("PY_DONE army panel on Tab, bindings=%d" % len(bindings))
