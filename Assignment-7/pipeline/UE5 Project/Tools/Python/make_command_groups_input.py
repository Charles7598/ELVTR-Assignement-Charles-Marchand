"""Command group keys Ctrl+1, Ctrl+2, Ctrl+3 (designer 2026-11-17, W2-UI-09). Editor tooling only, safe to run twice.
Creates /Game/DarkTouch/Input/IA_CtrlModifier (held Ctrl, the chord) and IA_SelectGroup1..3, sets them on
DA_InputConfig (CtrlModifierAction, SelectGroupActions) and adds their bindings.
usage: run_ue_python.ps1 -Script make_command_groups_input.py   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
FOLDER = "/Game/DarkTouch/Input/"
CONFIG = "/Game/DarkTouch/Data/DA_InputConfig"


def make_action(name, template):
    path = FOLDER + name
    if not EAL.does_asset_exist(path):
        if EAL.duplicate_asset(FOLDER + template, path) is None:
            raise RuntimeError("PY_FAIL could not create " + path)
    return unreal.load_asset(path)


def key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k


config = unreal.load_asset(CONFIG)
bindings = list(config.get_editor_property("bindings"))
for b in bindings:
    unreal.log("PY_BINDING %s key=%s shift=%s" % (b.get_editor_property("mapping_name"), b.get_editor_property("key").get_editor_property("key_name"), b.get_editor_property("with_shift")))

ours = {"CtrlModifier", "CtrlModifierRight", "SelectGroup1", "SelectGroup2", "SelectGroup3"}
taken = [str(b.get_editor_property("mapping_name")) for b in bindings
         if str(b.get_editor_property("key").get_editor_property("key_name")) in ("LeftControl", "RightControl")
         and str(b.get_editor_property("mapping_name")) not in ours]
if taken:
    raise RuntimeError("PY_FAIL Ctrl is already bound to %s" % taken)

ctrl = make_action("IA_CtrlModifier", "IA_ShiftModifier")
groups = [make_action("IA_SelectGroup%d" % (i + 1), "IA_ToggleCursor") for i in range(3)]
config.set_editor_property("ctrl_modifier_action", ctrl)
config.set_editor_property("select_group_actions", groups)

existing = {str(b.get_editor_property("mapping_name")) for b in bindings}
wanted = [("CtrlModifier", ctrl, "LeftControl", False, False, "Ctrl"),
          ("CtrlModifierRight", ctrl, "RightControl", False, False, "Ctrl (right)")]
wanted += [("SelectGroup%d" % (i + 1), groups[i], ["One", "Two", "Three"][i], True, True, "Command group %d" % (i + 1)) for i in range(3)]
for name, action, key_name, physical, with_ctrl, display in wanted:
    if name in existing:
        continue
    binding = unreal.DTKeyBinding()
    binding.set_editor_property("mapping_name", name)
    binding.set_editor_property("action", action)
    binding.set_editor_property("key", key(key_name))
    binding.set_editor_property("physical_position", physical)
    binding.set_editor_property("with_ctrl", with_ctrl)
    binding.set_editor_property("display_name", unreal.Text(display))
    bindings.append(binding)
config.set_editor_property("bindings", bindings)

for asset in [ctrl] + groups + [config]:
    if not EAL.save_loaded_asset(asset, False):
        raise RuntimeError("PY_FAIL save failed")
unreal.log("PY_DONE command groups on Ctrl+1/2/3, bindings=%d" % len(bindings))
