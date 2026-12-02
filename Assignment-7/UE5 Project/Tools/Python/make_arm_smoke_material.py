"""Smoke material for the Hero arm aura (designer 2026-11-03: rising smoke, not balls). Editor tooling only.
Imports SourceArt/VFX/T_ArmSmoke_Wisps.png (Tools/Blender/vfx/make_smoke_wisps.py: 2x2 atlas of wisps) as a linear mask
and builds M_ArmSmoke: unlit translucent particle material.
  - the sprite's sub-image comes from the particle (ParticleSubUV, 2x2 set on the Niagara sprite renderer)
  - Emissive = particle colour x wisp x EmissiveBoost (the colour is HDR in Niagara, so it glows)
  - Opacity = the wisp eroded by the particle alpha: as alpha fades, the thin parts disappear first (smoke thinning out)
usage: run_ue_python.ps1 -Script make_arm_smoke_material.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

PNG = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/VFX/T_ArmSmoke_Wisps.png"
DIR = "/Game/DarkTouch/VFX"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
EMISSIVE_BOOST = 1.0   # extra multiplier on the particle colour (tune the colour in Niagara first)
OPACITY_GAIN = 1.6     # how dense the smoke reads

# --- texture ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", PNG)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "T_ArmSmoke_Wisps")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
tex = unreal.load_asset(DIR + "/T_ArmSmoke_Wisps")
if tex is None:
    raise RuntimeError("texture import failed: " + PNG)
tex.set_editor_property("srgb", False)
tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
EAL.save_loaded_asset(tex, False)

# --- material ---
path = DIR + "/M_ArmSmoke"
if EAL.does_asset_exist(path):
    EAL.delete_asset(path)
mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_ArmSmoke", DIR, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("used_with_niagara_sprites", True)

subuv = MEL.create_material_expression(mat, unreal.MaterialExpressionParticleSubUV, -900, 0)
subuv.set_editor_property("texture", tex)
subuv.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
pcol = MEL.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -900, 300)

boost = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, -200)
boost.set_editor_property("parameter_name", "EmissiveBoost")
boost.set_editor_property("default_value", EMISSIVE_BOOST)
gain = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 500)
gain.set_editor_property("parameter_name", "OpacityGain")
gain.set_editor_property("default_value", OPACITY_GAIN)

# Emissive = colour.rgb * wisp * boost
mul1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -500, 0)
MEL.connect_material_expressions(pcol, "RGB", mul1, "A")
MEL.connect_material_expressions(subuv, "R", mul1, "B")
mul2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 0)
MEL.connect_material_expressions(mul1, "", mul2, "A")
MEL.connect_material_expressions(boost, "", mul2, "B")
MEL.connect_material_property(mul2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

# Opacity = saturate(wisp * gain - (1 - alpha))
mul3 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -500, 400)
MEL.connect_material_expressions(subuv, "R", mul3, "A")
MEL.connect_material_expressions(gain, "", mul3, "B")
oneminus = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -500, 600)
MEL.connect_material_expressions(pcol, "A", oneminus, "")
sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, -300, 450)
MEL.connect_material_expressions(mul3, "", sub, "A")
MEL.connect_material_expressions(oneminus, "", sub, "B")
sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, -150, 450)
MEL.connect_material_expressions(sub, "", sat, "")
MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)

MEL.recompile_material(mat)
EAL.save_loaded_asset(mat, False)
L.log("SMOKE material %s, texture %s (%dx%d)" % (mat.get_path_name(), tex.get_path_name(), tex.blueprint_get_size_x(), tex.blueprint_get_size_y()))
