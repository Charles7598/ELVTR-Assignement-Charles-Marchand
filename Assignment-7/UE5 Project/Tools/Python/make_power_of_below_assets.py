"""Power of Below, first version (canon: the personal offensive cooldown; look from the designer's concept, 2026-11-15:
Agentic Documentation/images/power-of-below-concept.webp). Editor tooling only, safe to run twice. Builds
/Game/DarkTouch/VFX/PowerOfBelow:
- MI_PowerOfBelowCircle: the ground-zone circle (M_GroundZone) in the arm's cyan-turquoise, under the hero for the buff;
- NS_PowerOfBelowBurst: a copy of Raw Nova's burst, the shout at the hero's feet;
- NS_PowerOfBelowAura: a copy of Frenzy's aura (flames of smoke on the body, coloured by the game: the arm's cyan),
  the arm's aura spread over the whole body;
imports the icon, makes DA_SpellEffect_PowerOfBelow and DA_Spell_PowerOfBelow and puts the spell on the first free key.
Canon numbers (designer, 2026-10-29, provisional): 15 s, every 120 s; GCD 0.75 s, cast times halved, spenders (Souls)
instant, Splinters recharge 3 s.
usage: run_ue_python.ps1 -Script make_power_of_below_assets.py   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/PowerOfBelow"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
CYAN = unreal.LinearColor(0.05, 0.75, 0.63, 1.0)   # the arm's cyan-turquoise #3FE0D0 (linear)

DURATION = 15.0       # canon
COOLDOWN = 120.0      # canon (on the spell)
GCD = 0.75            # canon
CAST_SCALE = 0.5      # canon: cast times halved
SPLINTERS = 3.0       # canon: Splinters recharge
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11, 4, 5, 6, 7, 8)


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


def copy(src, dst):
    if not EAL.does_asset_exist(dst) and not EAL.duplicate_asset(src, dst):
        fail("could not copy " + src)
    return load(dst)


if not EAL.does_directory_exist(VFX):
    EAL.make_directory(VFX)

# --- The cyan circle ---
circle_path = VFX + "/MI_PowerOfBelowCircle"
if EAL.does_asset_exist(circle_path):
    circle = load(circle_path)
else:
    circle = TOOLS.create_asset("MI_PowerOfBelowCircle", VFX, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
circle.set_editor_property("parent", load("/Game/DarkTouch/VFX/Combat/M_GroundZone"))
MEL.set_material_instance_vector_parameter_value(circle, "ZoneColor", CYAN)
MEL.update_material_instance(circle)
save(circle)

# --- The shout's burst and the aura over the body ---
burst = copy("/Game/DarkTouch/VFX/Combat/NS_RawNova", VFX + "/NS_PowerOfBelowBurst")
aura = copy("/Game/DarkTouch/VFX/Frenzy/NS_FrenzyAura", VFX + "/NS_PowerOfBelowAura")
save(burst)
save(aura)

# --- Icon ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_PowerOfBelow.png").replace("\\", "/"))
task.set_editor_property("destination_path", "/Game/DarkTouch/UI/SpellIcons")
task.set_editor_property("destination_name", "T_Icon_PowerOfBelow")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
icon = load("/Game/DarkTouch/UI/SpellIcons/T_Icon_PowerOfBelow")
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
effect = data_asset("DA_SpellEffect_PowerOfBelow", unreal.DTSpellEffect_PowerOfBelow)
effect.set_editor_property("duration", DURATION)
effect.set_editor_property("global_cooldown", GCD)
effect.set_editor_property("cast_time_scale", CAST_SCALE)
souls = unreal.GameplayTag()
souls.import_text('(TagName="Resource.Souls")')
if str(souls.export_text()).find("Resource.Souls") < 0:
    fail("gameplay tag not found: Resource.Souls")
effect.set_editor_property("spender_resource", souls)
effect.set_editor_property("splinters_spell", load(DATA + "/DA_Spell_Splinters"))
effect.set_editor_property("splinters_recharge", SPLINTERS)
effect.set_editor_property("burst_system", burst)
effect.set_editor_property("aura_system", aura)
effect.set_editor_property("circle_material", circle)
effect.set_editor_property("cast_sounds", [])   # SND-025 (activation), still to generate.
effect.set_editor_property("end_sounds", [])    # SND-027 (end), still to generate.
save(effect)
unreal.log("PY_ POB spender tag %s splinters %s" % (effect.get_editor_property("spender_resource"), effect.get_editor_property("splinters_spell").get_name()))

spell = data_asset("DA_Spell_PowerOfBelow", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Power of Below"))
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
    free = [i for i in PREFERRED_SLOTS if i < len(slots) and slots[i] is None]
    if not free:
        unreal.log_warning("PY_ POB no free action bar slot: Power of Below is not on the bar")
    else:
        slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
unreal.log("PY_ POB bar %s" % " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)))
unreal.log("PY_DONE make_power_of_below_assets")
