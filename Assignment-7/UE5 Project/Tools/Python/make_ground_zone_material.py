"""Ground zone shown while Raw Nova is cast (designer 2026-11-08). Editor tooling only, safe to run twice.
Builds M_GroundZone (decal: a cyan edge and a faint fill) and assigns it to DA_SpellEffect_RawNova. The look is tuned
through the material parameters ZoneColor, Intensity, FillOpacity, EdgeStart, EdgeSoftness, OuterSoftness, FloorStart, FloorSoftness.
The inside (W2-GP-06): RuneIntensity, RuneGlow, RuneSpeed, RimGlow, RimGlowPower.
usage: run_ue_python.ps1 -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
DIR = "/Game/DarkTouch/VFX/Combat"
NAME = "M_GroundZone"
PATH = DIR + "/" + NAME
EFFECT = "/Game/DarkTouch/Data/DA_SpellEffect_RawNova"
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)  # #3FE0D0 (art-direction.md), linear

# The runes drawn by Tools/Blender/vfx/make_ground_zone_runes.py (designer 2026-11-09, W2-GP-06). Masks: no colour management.
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(PROJECT, "SourceArt", "VFX", "RawNova", "T_GroundZone_Runes.png").replace("\\", "/"))
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "T_GroundZone_Runes")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
runes_texture = unreal.load_asset(DIR + "/T_GroundZone_Runes")
if runes_texture is None:
    raise RuntimeError("could not import the rune texture")
runes_texture.set_editor_property("srgb", False)
runes_texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
runes_texture.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
runes_texture.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
if not EAL.save_loaded_asset(runes_texture, False):
    raise RuntimeError("could not save the rune texture")

if EAL.does_asset_exist(PATH):
    mat = unreal.load_asset(PATH)
    MEL.delete_all_material_expressions(mat)
else:
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DIR, unreal.Material, unreal.MaterialFactoryNew())
if mat is None:
    raise RuntimeError("could not create " + PATH)

mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)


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


def single(cls, source, x, y):
    n = node(cls, x, y)
    MEL.connect_material_expressions(source, "", n, "")
    return n


# d = 0 at the centre, 1 on the edge of the circle.
uv = node(unreal.MaterialExpressionTextureCoordinate, -1400, 0)
centre = node(unreal.MaterialExpressionConstant2Vector, -1400, 150)
centre.set_editor_property("r", 0.5)
centre.set_editor_property("g", 0.5)
to_centre = op(unreal.MaterialExpressionDistance, uv, centre, -1200, 50)
two = node(unreal.MaterialExpressionConstant, -1200, 200)
two.set_editor_property("r", 2.0)
d = op(unreal.MaterialExpressionMultiply, to_centre, two, -1000, 100)

# inside = 1 in the circle, 0 outside (a short soft border).
inner = single(unreal.MaterialExpressionOneMinus, d, -800, 0)
inside = single(unreal.MaterialExpressionSaturate, op(unreal.MaterialExpressionMultiply, inner, scalar("OuterSoftness", 60.0, -800, 100), -600, 50), -400, 50)

# band = rises toward the edge.
offset = op(unreal.MaterialExpressionSubtract, d, scalar("EdgeStart", 0.93, -800, 300), -600, 250)
band = single(unreal.MaterialExpressionSaturate, op(unreal.MaterialExpressionMultiply, offset, scalar("EdgeSoftness", 25.0, -600, 400), -400, 300), -200, 300)

fill_and_band = op(unreal.MaterialExpressionAdd, scalar("FillOpacity", 0.05, -200, 450), band, 0, 350)

# Inside: the still drawing (R) with its glow (B), and the band of runes (G) that turns slowly.
still = node(unreal.MaterialExpressionTextureSample, -1000, -700)
still.set_editor_property("texture", runes_texture)
still.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
MEL.connect_material_expressions(uv, "", still, "UVs")
time_node = node(unreal.MaterialExpressionTime, -1400, -500)
turn_time = op(unreal.MaterialExpressionMultiply, time_node, scalar("RuneSpeed", 0.06, -1400, -400), -1200, -450)
rotator = node(unreal.MaterialExpressionRotator, -1000, -450)
rotator.set_editor_property("center_x", 0.5)
rotator.set_editor_property("center_y", 0.5)
rotator.set_editor_property("speed", 1.0)
MEL.connect_material_expressions(uv, "", rotator, "Coordinate")
MEL.connect_material_expressions(turn_time, "", rotator, "Time")
turning = node(unreal.MaterialExpressionTextureSample, -800, -450)
turning.set_editor_property("texture", runes_texture)
turning.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
MEL.connect_material_expressions(rotator, "", turning, "UVs")


def from_output(source, output, factor, x, y):
    n = node(unreal.MaterialExpressionMultiply, x, y)
    MEL.connect_material_expressions(source, output, n, "A")
    MEL.connect_material_expressions(factor, "", n, "B")
    return n


rune_strength = scalar("RuneIntensity", 1.0, -600, -300)
drawing = op(unreal.MaterialExpressionAdd, from_output(still, "R", rune_strength, -400, -700), from_output(turning, "G", rune_strength, -400, -500), -200, -600)
drawing = op(unreal.MaterialExpressionAdd, drawing, from_output(still, "B", scalar("RuneGlow", 0.18, -600, -850), -400, -850), 0, -700)
power = node(unreal.MaterialExpressionPower, -600, 500)
MEL.connect_material_expressions(d, "", power, "Base")
MEL.connect_material_expressions(scalar("RimGlowPower", 6.0, -800, 550), "", power, "Exp")
rim = op(unreal.MaterialExpressionMultiply, power, scalar("RimGlow", 0.1, -600, 650), -400, 500)
inner_look = op(unreal.MaterialExpressionAdd, drawing, rim, 100, -300)
zone = op(unreal.MaterialExpressionMultiply, inside, op(unreal.MaterialExpressionAdd, fill_and_band, inner_look, 150, 100), 300, 200)

# floor = 1 on flat surfaces, 0 on walls: the zone must not smear up the walls it is projected on.
world_normal = node(unreal.MaterialExpressionSceneTexture, -800, 600)
world_normal.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_WORLD_NORMAL)
normal_z = node(unreal.MaterialExpressionComponentMask, -600, 600)
for channel, on in (("r", False), ("g", False), ("b", True), ("a", False)):
    normal_z.set_editor_property(channel, on)
MEL.connect_material_expressions(world_normal, "Color", normal_z, "")
above_floor = op(unreal.MaterialExpressionSubtract, normal_z, scalar("FloorStart", 0.6, -600, 750), -400, 650)
floor = single(unreal.MaterialExpressionSaturate, op(unreal.MaterialExpressionMultiply, above_floor, scalar("FloorSoftness", 10.0, -400, 800), -200, 700), 0, 700)

opacity = single(unreal.MaterialExpressionSaturate, op(unreal.MaterialExpressionMultiply, zone, floor, 400, 400), 600, 400)
MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)

color = node(unreal.MaterialExpressionVectorParameter, 0, -200)
color.set_editor_property("parameter_name", "ZoneColor")
color.set_editor_property("default_value", CYAN)
emissive = op(unreal.MaterialExpressionMultiply, color, scalar("Intensity", 2.0, 0, -50), 250, -150)
MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

MEL.recompile_material(mat)

effect = unreal.load_asset(EFFECT)
if effect is None:
    raise RuntimeError("missing " + EFFECT)
effect.set_editor_property("zone_material", mat)
if not (EAL.save_loaded_asset(mat, False) and EAL.save_loaded_asset(effect, False)):
    raise RuntimeError("save failed")
unreal.log("GROUND_ZONE_OK")
