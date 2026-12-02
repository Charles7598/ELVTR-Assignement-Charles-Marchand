"""Frenzy, first version (canon: a timed buff on the soldiers; look from the designer's concept, 2026-11-15).
Editor tooling only, safe to run twice. Builds /Game/DarkTouch/VFX/Frenzy:
- MI_FrenzyCircle: the rune circle of Raw Nova (M_GroundZone) in blood red, under each raging soldier;
- NS_FrenzyShout: a copy of Raw Nova's burst, the wave of the shout at the hero's feet;
imports the icon, makes DA_SpellEffect_Frenzy and DA_Spell_Frenzy and puts the spell on the first free key.
The raging aura (NS_FrenzyAura) is made in the editor by mcp_make_frenzy_aura.py, which also assigns it.
Canon numbers (designer, 2026-11-15, W2-GP-54): 10 s, +30 % damage, +30 % attack speed, every soldier, 60 s cooldown, no cost.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/Frenzy"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
BLOOD = unreal.LinearColor(0.578, 0.013, 0.021, 1.0)  # #C81E28: a dark blood red, apart from the enemies' orange

DURATION = 10.0       # canon (W2-GP-54)
BONUS = 0.3           # canon: +30 % damage and attack speed
COOLDOWN = 60.0       # canon
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11)


def fail(msg):
    raise RuntimeError("PY_FAIL " + msg)


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        fail("could not save %s" % asset.get_name())


def load(path):
    asset = unreal.load_asset(path)
    if asset is None:
        fail("missing " + path)
    return asset


# --- The red circle ---
circle_path = VFX + "/MI_FrenzyCircle"
if EAL.does_asset_exist(circle_path):
    circle = load(circle_path)
else:
    circle = TOOLS.create_asset("MI_FrenzyCircle", VFX, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
circle.set_editor_property("parent", load("/Game/DarkTouch/VFX/Combat/M_GroundZone"))
MEL.set_material_instance_vector_parameter_value(circle, "ZoneColor", BLOOD)
MEL.update_material_instance(circle)
save(circle)

# --- The shout's wave ---
shout_path = VFX + "/NS_FrenzyShout"
if not EAL.does_asset_exist(shout_path):
    if not EAL.duplicate_asset("/Game/DarkTouch/VFX/Combat/NS_RawNova", shout_path):
        fail("could not copy NS_RawNova")
shout = load(shout_path)
save(shout)

# --- Icon ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_Frenzy.png").replace("\\", "/"))
task.set_editor_property("destination_path", "/Game/DarkTouch/UI/SpellIcons")
task.set_editor_property("destination_name", "T_Icon_Frenzy")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
icon = load("/Game/DarkTouch/UI/SpellIcons/T_Icon_Frenzy")
icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
icon.set_editor_property("never_stream", True)
save(icon)


def data_asset(name, cls):
    p = DATA + "/" + name
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return TOOLS.create_asset(name, DATA, cls, factory)


# --- The spell ---
effect = data_asset("DA_SpellEffect_Frenzy", unreal.DTSpellEffect_Frenzy)
effect.set_editor_property("duration", DURATION)
effect.set_editor_property("damage_bonus", BONUS)
effect.set_editor_property("attack_speed_bonus", BONUS)
effect.set_editor_property("no_soldier_text", unreal.Text("Aucun soldat debout pour entendre ton cri"))
effect.set_editor_property("shout_system", shout)
effect.set_editor_property("circle_material", circle)
effect.set_editor_property("cast_sounds", [])   # SND-022 (Frenzy, buff), still to generate.
save(effect)

spell = data_asset("DA_Spell_Frenzy", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Frenzy"))
spell.set_editor_property("cast_time", 0.0)
spell.set_editor_property("cooldown", COOLDOWN)
spell.set_editor_property("castable_while_moving", True)
spell.set_editor_property("effect", effect)
spell.set_editor_property("icon", icon)
save(spell)

bar = load(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
while len(slots) < 12:
    slots.append(None)
if spell not in slots:
    free = [i for i in PREFERRED_SLOTS if slots[i] is None]
    if not free:
        fail("no free action bar slot for Frenzy")
    slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
unreal.log("PY_ FRENZY bar %s" % " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)))
unreal.log("PY_DONE make_frenzy_assets")
