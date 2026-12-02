"""The order bar's assets (W2-UI-11, "La Bascule", designer 2026-11-17). Editor tooling only, safe to run twice.
- Imports Art/UI/OrderIcons (drawn by make_order_icons.ps1) as UI textures in /Game/DarkTouch/UI/OrderIcons.
- Creates DA_Order_Attack, DA_Order_Protect, DA_Order_Move: spell assets used only to show an order in an action bar
  slot (icon and name); they are never cast (no effect, no cost, no cooldown, no global cooldown).
- Sets BP_DTPlayerCharacter's OrderSlots: Attack on slot 0 (A), Protect on slot 1 (E), Move on slot 2 (R).
usage: run_ue_python.ps1 -Script <full path>\\make_order_bar_assets.py   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
SRC = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", "..", "..", "Art", "UI", "OrderIcons"))
ICONS = "/Game/DarkTouch/UI/OrderIcons"
DATA = "/Game/DarkTouch/Data/"
TEMPLATE = DATA + "DA_Spell_Raise"
PLAYER_BP = "/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter"
ORDERS = [("Attack", "Attaquer", unreal.ArmyOrder.ATTACK, 0),
          ("Protect", "Protéger", unreal.ArmyOrder.PROTECT, 1),
          ("Move", "Bouger", unreal.ArmyOrder.MOVE, 2)]

tasks = []
for name, _, _, _ in ORDERS:
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, "T_Icon_Order%s.png" % name)
    task.destination_path = ICONS
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

slots = []
to_save = []
for name, label, order, slot_index in ORDERS:
    tex = unreal.load_asset("%s/T_Icon_Order%s" % (ICONS, name))
    if not tex:
        raise RuntimeError("PY_FAIL icon not imported: " + name)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("never_stream", True)
    path = DATA + "DA_Order_" + name
    if not EAL.does_asset_exist(path):
        if EAL.duplicate_asset(TEMPLATE, path) is None:
            raise RuntimeError("PY_FAIL could not create " + path)
    spell = unreal.load_asset(path)
    spell.set_editor_property("spell_tag", unreal.GameplayTag())
    spell.set_editor_property("display_name", unreal.Text(label))
    spell.set_editor_property("icon", tex)
    spell.set_editor_property("cast_time", 0.0)
    spell.set_editor_property("cooldown", 0.0)
    spell.set_editor_property("max_charges", 1)
    spell.set_editor_property("resource_tag", unreal.GameplayTag())
    spell.set_editor_property("resource_cost", 0)
    spell.set_editor_property("variable_cost", False)
    spell.set_editor_property("resource_gain", 0)
    spell.set_editor_property("triggers_global_cooldown", False)
    spell.set_editor_property("castable_during_global_cooldown", True)
    spell.set_editor_property("castable_during_other_cast", True)
    spell.set_editor_property("castable_while_moving", True)
    spell.set_editor_property("effect", None)
    order_slot = unreal.DTOrderSlot()
    order_slot.set_editor_property("order", order)
    order_slot.set_editor_property("slot_index", slot_index)
    order_slot.set_editor_property("display", spell)
    slots.append(order_slot)
    to_save += [tex, spell]

bp = unreal.load_asset(PLAYER_BP)
if not bp:
    raise RuntimeError("PY_FAIL no " + PLAYER_BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("order_slots", slots)
for asset in to_save + [bp]:
    if not EAL.save_loaded_asset(asset, False):
        raise RuntimeError("PY_FAIL save failed: %s" % asset.get_path_name())
check = unreal.get_default_object(unreal.load_asset(PLAYER_BP).generated_class()).get_editor_property("order_slots")
unreal.log("PY_DONE order bar assets: %s" % ", ".join("%s slot %d %s" % (s.get_editor_property("order"), s.get_editor_property("slot_index"),
                                                                       s.get_editor_property("display").get_name()) for s in check))
