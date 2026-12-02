"""Rot, first version (canon rule; look from the designer's concept, 2026-11-13). Editor tooling only, safe to run twice.
Builds /Game/DarkTouch/VFX/Rot (M_RotVeins, the overlay of veins growing from the strike, and copies of three Niagara
systems: NS_RotStrike, NS_RotPulse, NS_RotMist, tuned afterwards with mcp_make_rot_vfx.py), imports the icon, makes
DA_SpellEffect_Rot and DA_Spell_Rot, sets the later-tick proc chance (canon 1%) and puts the spell on the first free key.
Canon: instant, no Souls, a tick every 1 s for 10 s, refresh on recast. RANGE and TICK_DAMAGE are provisional.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/Rot"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)  # #3FE0D0 (art-direction.md), linear

# Provisional, not in the canon.
RANGE = 4000.0
TICK_DAMAGE = 12.0
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11)  # Q, E, R, F, Shift+Q, Shift+E, Shift+R

SYSTEMS = (("NS_RotStrike", "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Impact"),
           ("NS_RotPulse", "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Impact"),
           ("NS_RotMist", "/Game/DarkTouch/VFX/CorpseAura/NS_SoldierMist"),
           ("NS_RotStrikeSmoke", "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"))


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


# --- The veins texture (Tools/Blender/vfx/make_rot_veins.py): R = crack core, G = its outline ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(PROJECT, "SourceArt", "VFX", "Rot", "T_Rot_Veins.png").replace("\\", "/"))
task.set_editor_property("destination_path", VFX)
task.set_editor_property("destination_name", "T_Rot_Veins")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
vein_texture = load(VFX + "/T_Rot_Veins")
vein_texture.set_editor_property("srgb", False)
vein_texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
save(vein_texture)

# --- The veins: an overlay on the body, growing from the strike (Origin, Reach) and flashing at each tick (Pulse) ---
path = VFX + "/M_RotVeins"
if EAL.does_asset_exist(path):
    mat = unreal.load_asset(path)
    MEL.delete_all_material_expressions(mat)
else:
    mat = TOOLS.create_asset("M_RotVeins", VFX, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("used_with_skeletal_mesh", True)
mat.set_editor_property("used_with_clothing", True)


def node(cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def op(cls, a, b, x, y):
    n = node(cls, x, y)
    MEL.connect_material_expressions(a, "", n, "A")
    MEL.connect_material_expressions(b, "", n, "B")
    return n


mul, add, sub, div = (unreal.MaterialExpressionMultiply, unreal.MaterialExpressionAdd,
                      unreal.MaterialExpressionSubtract, unreal.MaterialExpressionDivide)

# Designer, 2026-11-13 (W2-GP-46): veins like the concept, branching cracks with a dark outline. The texture is made by
# Tools/Blender/vfx/make_rot_veins.py: R = the bright core of each crack, G = its outline.
uv = op(mul, node(unreal.MaterialExpressionTextureCoordinate, -1800, -300), scalar("VeinTiling", 4.0, -1800, -150), -1600, -250)
veins = node(unreal.MaterialExpressionTextureSample, -1400, -300)
veins.set_editor_property("texture", vein_texture)
veins.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
MEL.connect_material_expressions(uv, "", veins, "UVs")

origin = node(unreal.MaterialExpressionVectorParameter, -1800, 150)
origin.set_editor_property("parameter_name", "Origin")
origin_rgb = node(unreal.MaterialExpressionComponentMask, -1600, 150)
for channel, keep in (("r", True), ("g", True), ("b", True), ("a", False)):
    origin_rgb.set_editor_property(channel, keep)
MEL.connect_material_expressions(origin, "", origin_rgb, "")
distance = op(unreal.MaterialExpressionDistance, node(unreal.MaterialExpressionWorldPosition, -1600, 300), origin_rgb, -1400, 200)
inside = op(div, op(sub, scalar("Reach", 0.0, -1400, 50), distance, -1200, 100), scalar("Softness", 25.0, -1200, 250), -1000, 150)
mask = node(unreal.MaterialExpressionSaturate, -800, 150)
MEL.connect_material_expressions(inside, "", mask, "")

# Designer, 2026-11-13: the pulse must read. Between ticks the veins rest dim (PulseBase); at a tick they flash well
# above full strength (PulseBase + PulseBoost) and fall back fast (Pulse squared: the C++ sends 1 -> 0 over PulseTime).
pulse_in = scalar("Pulse", 0.0, -1400, 450)
pulse_sq = op(mul, pulse_in, pulse_in, -1200, 450)
pulse = op(add, scalar("PulseBase", 0.3, -1000, 400), op(mul, pulse_sq, scalar("PulseBoost", 3.0, -1200, 550), -1000, 500), -800, 450)
tint = node(unreal.MaterialExpressionVectorParameter, -800, -450)
tint.set_editor_property("parameter_name", "VeinColor")
tint.set_editor_property("default_value", CYAN)
outline_color = node(unreal.MaterialExpressionVectorParameter, -800, -650)
outline_color.set_editor_property("parameter_name", "OutlineColor")
outline_color.set_editor_property("default_value", unreal.LinearColor(0.002, 0.008, 0.009, 1.0))  # deep shadow, a touch of teal
# The crack: its core glows cyan (brighter at a tick), on a dark outline; a faint cyan halo along the outline.
glowing = op(mul, op(mul, tint, scalar("VeinIntensity", 6.0, -1000, -450), -800, -350), pulse, -600, -350)
crack = node(unreal.MaterialExpressionLinearInterpolate, -400, -450)
MEL.connect_material_expressions(outline_color, "", crack, "A")
MEL.connect_material_expressions(glowing, "", crack, "B")
MEL.connect_material_expressions(veins, "R", crack, "Alpha")
halo = op(mul, op(mul, tint, scalar("HaloGlow", 0.25, -800, -200), -600, -200), pulse, -400, -200)
halo_g = node(unreal.MaterialExpressionMultiply, -250, -200)
MEL.connect_material_expressions(halo, "", halo_g, "A")
MEL.connect_material_expressions(veins, "G", halo_g, "B")
emissive = op(add, crack, halo_g, -100, -350)
# Opacity: the core fully, the outline at OutlineOpacity, only where the veins have spread to.
core_o = node(unreal.MaterialExpressionMultiply, -600, 200)
MEL.connect_material_expressions(veins, "R", core_o, "A")
MEL.connect_material_expressions(scalar("CoreOpacity", 1.0, -800, 250), "", core_o, "B")
outline_o = node(unreal.MaterialExpressionMultiply, -600, 320)
MEL.connect_material_expressions(veins, "G", outline_o, "A")
MEL.connect_material_expressions(scalar("OutlineOpacity", 0.85, -800, 370), "", outline_o, "B")
opacity = node(unreal.MaterialExpressionSaturate, 0, 200)
MEL.connect_material_expressions(op(mul, op(unreal.MaterialExpressionMax, core_o, outline_o, -400, 250), mask, -200, 250), "", opacity, "")
MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(mat)
save(mat)

# --- Niagara copies ---
systems = {}
for name, source in SYSTEMS:
    p = VFX + "/" + name
    if not EAL.does_asset_exist(p):
        if not EAL.duplicate_asset(source, p):
            fail("could not copy " + source)
    systems[name] = load(p)
    save(systems[name])

# --- Icon ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_Rot.png").replace("\\", "/"))
task.set_editor_property("destination_path", "/Game/DarkTouch/UI/SpellIcons")
task.set_editor_property("destination_name", "T_Icon_Rot")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
icon = load("/Game/DarkTouch/UI/SpellIcons/T_Icon_Rot")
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
effect = data_asset("DA_SpellEffect_Rot", unreal.DTSpellEffect_Rot)
effect.set_editor_property("range", RANGE)
effect.set_editor_property("tick_damage", TICK_DAMAGE)
effect.set_editor_property("tick_interval", 1.0)
effect.set_editor_property("duration", 10.0)
effect.set_editor_property("no_target_text", unreal.Text("Aucun ennemi sous le viseur (%d m max)" % int(RANGE / 100)))
effect.set_editor_property("thread_mesh", load("/Engine/BasicShapes/Cylinder"))
effect.set_editor_property("thread_material", load("/Game/DarkTouch/VFX/Swap/M_SwapLink"))
effect.set_editor_property("strike_system", None)  # Designer, 2026-11-13: no burst, only the veins on the body
effect.set_editor_property("strike_sounds", [load("/Game/DarkTouch/Audio/SW_Rot_Impact_%d" % i) for i in range(1, 5)])
effect.set_editor_property("vein_material", mat)
effect.set_editor_property("pulse_system", None)  # Designer, 2026-11-13: the tick shows on the veins only
effect.set_editor_property("mist_system", systems["NS_RotMist"])
effect.set_editor_property("strike_smoke_system", systems["NS_RotStrikeSmoke"])  # Designer, 2026-11-13: a spike of smoke at the first strike
effect.set_editor_property("strike_smoke_time", 0.5)
effect.set_editor_property("mist_colors", {"AuraColor": unreal.LinearColor(0.004, 0.005, 0.007, 1.0), "EdgeColor": CYAN})
effect.set_editor_property("mist_floats", {"Glow": 2.0, "Fade": 1.0})
effect.set_editor_property("tick_sounds", [])  # SND-024, still to generate.
effect.set_editor_property("pulse_time", 0.5)  # the flash of a tick, falling back fast (squared in M_RotVeins)
effect.set_editor_property("cast_sounds", [])
save(effect)

spell = data_asset("DA_Spell_Rot", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Rot"))
spell.set_editor_property("cast_time", 0.0)
spell.set_editor_property("cooldown", 0.0)
spell.set_editor_property("castable_while_moving", True)
spell.set_editor_property("resource_gain", 0)
spell.set_editor_property("effect", effect)
spell.set_editor_property("icon", icon)
save(spell)

combat = load(DATA + "/DA_CombatConfig")
combat.set_editor_property("later_tick_proc_chance", 0.01)
save(combat)

bar = load(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
while len(slots) < 12:
    slots.append(None)
if spell not in slots:
    free = [i for i in PREFERRED_SLOTS if slots[i] is None]
    if not free:
        fail("no free action bar slot for Rot")
    slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
unreal.log("PY_ ROT bar " + " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)))
unreal.log("PY_DONE make_rot_assets")
