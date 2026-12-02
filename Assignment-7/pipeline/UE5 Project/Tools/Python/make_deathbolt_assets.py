"""Deathbolt projectile look, v1 (designer 2026-11-03, W1-VFX-07). Editor tooling only.
Imports SourceArt/VFX/Deathbolt/ (Tools/Blender/vfx/make_deathbolt.py: SM_Deathbolt.fbx + T_Deathbolt_Veins.png) into
/Game/DarkTouch/VFX/Deathbolt, builds M_Deathbolt (black obsidian, emissive cyan veins, glowing tip, cyan fresnel rim)
and MI_Deathbolt, and assigns mesh + instance on BP_DTProjectile.
  - vertex colour R = glow along the length (1 at the tip), G = barb points (from the Blender script)
  - every look value is a material parameter, tuned in MI_Deathbolt
usage: run_ue_python.ps1 -Script make_deathbolt_assets.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

SRC = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/VFX/Deathbolt"
DIR = "/Game/DarkTouch/VFX/Deathbolt"
BP = "/Game/DarkTouch/Blueprints/BP_DTProjectile"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)   # #3FE0D0 (art-direction.md), linear


def import_file(filename, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", SRC + "/" + filename)
    task.set_editor_property("destination_path", DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    asset = unreal.load_asset(DIR + "/" + name)
    if asset is None:
        raise RuntimeError("import failed: " + filename)
    return asset


# --- mesh ---
opt = unreal.FbxImportUI()
opt.set_editor_property("import_mesh", True)
opt.set_editor_property("import_materials", False)
opt.set_editor_property("import_textures", False)
opt.set_editor_property("import_as_skeletal", False)
opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
sm = opt.get_editor_property("static_mesh_import_data")
sm.set_editor_property("combine_meshes", True)
sm.set_editor_property("auto_generate_collision", False)
sm.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
if EAL.does_asset_exist(DIR + "/SM_Deathbolt"):
    EAL.delete_asset(DIR + "/SM_Deathbolt")   # a reimport keeps old material slots: start clean, one slot
mesh = import_file("SM_Deathbolt.fbx", "SM_Deathbolt", opt)
b = mesh.get_bounding_box()
L.log("MESH %s bounds min %s max %s" % (mesh.get_path_name(), b.min, b.max))

# --- vein texture ---
tex = import_file("T_Deathbolt_Veins.png", "T_Deathbolt_Veins")
tex.set_editor_property("srgb", False)
tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
EAL.save_loaded_asset(tex, False)

# --- material ---
path = DIR + "/M_Deathbolt"
if EAL.does_asset_exist(path):
    EAL.delete_asset(path)
mat = TOOLS.create_asset("M_Deathbolt", DIR, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("used_with_niagara_mesh_particles", True)   # the trail's shards are mini bolts


def node(cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def vector(name, colour, x, y):
    n = node(unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", colour)
    return n


def op(cls, a, b, x, y, a_out="", b_out=""):
    n = node(cls, x, y)
    MEL.connect_material_expressions(a, a_out, n, "A")
    MEL.connect_material_expressions(b, b_out, n, "B")
    return n


body = vector("BodyColor", unreal.LinearColor(0.008, 0.010, 0.012, 1.0), -400, -500)
MEL.connect_material_property(body, "", unreal.MaterialProperty.MP_BASE_COLOR)
rough = scalar("Roughness", 0.3, -400, -380)
MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

glow = vector("GlowColor", CYAN, -1400, 0)
tipcol = vector("TipColor", unreal.LinearColor(0.75, 1.0, 1.0, 1.0), -1400, 500)
vcol = node(unreal.MaterialExpressionVertexColor, -1600, 250)

# veins: texture x VeinIntensity, brighter toward the tip (lerp 0.25..1 by R)
uv = node(unreal.MaterialExpressionTextureCoordinate, -2000, -300)
tiling = scalar("VeinTiling", 1.5, -2000, -150)
uvs = op(unreal.MaterialExpressionMultiply, uv, tiling, -1800, -250)
veins = node(unreal.MaterialExpressionTextureSample, -1600, -300)
veins.set_editor_property("texture", tex)
veins.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
MEL.connect_material_expressions(uvs, "", veins, "UVs")
lerp = node(unreal.MaterialExpressionLinearInterpolate, -1400, -200)
lerp.set_editor_property("const_a", 0.25)
lerp.set_editor_property("const_b", 1.0)
MEL.connect_material_expressions(vcol, "R", lerp, "Alpha")
vein_i = scalar("VeinIntensity", 6.0, -1400, -350)
v1 = op(unreal.MaterialExpressionMultiply, veins, lerp, -1200, -300, "R")
v2 = op(unreal.MaterialExpressionMultiply, v1, vein_i, -1050, -300)

# rim: fresnel x FresnelIntensity
fres = node(unreal.MaterialExpressionFresnel, -1400, 100)
fexp = scalar("FresnelExponent", 3.0, -1600, 100)
MEL.connect_material_expressions(fexp, "", fres, "ExponentIn")
fres_i = scalar("FresnelIntensity", 2.5, -1400, 200)
f1 = op(unreal.MaterialExpressionMultiply, fres, fres_i, -1200, 100)

# barb points: G x BarbIntensity
barb_i = scalar("BarbIntensity", 3.0, -1400, 320)
g1 = op(unreal.MaterialExpressionMultiply, vcol, barb_i, -1200, 300, "G")

cyan_sum = op(unreal.MaterialExpressionAdd, op(unreal.MaterialExpressionAdd, v2, f1, -900, -100), g1, -750, 0)
cyan = op(unreal.MaterialExpressionMultiply, glow, cyan_sum, -600, 0)

# tip: TipColor x R^TipPower x TipIntensity (near white at the point)
tpow = scalar("TipPower", 8.0, -1600, 600)
powr = node(unreal.MaterialExpressionPower, -1200, 550)   # inputs are Base / Exp, not A / B
MEL.connect_material_expressions(vcol, "R", powr, "Base")
MEL.connect_material_expressions(tpow, "", powr, "Exp")
tip_i = scalar("TipIntensity", 25.0, -1200, 700)
t1 = op(unreal.MaterialExpressionMultiply, powr, tip_i, -1000, 600)
tip = op(unreal.MaterialExpressionMultiply, tipcol, t1, -800, 550)

emis = op(unreal.MaterialExpressionAdd, cyan, tip, -400, 200)
MEL.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(mat)
EAL.save_loaded_asset(mat, False)

mi_path = DIR + "/MI_Deathbolt"
if EAL.does_asset_exist(mi_path):
    mi = unreal.load_asset(mi_path)
else:
    mi = TOOLS.create_asset("MI_Deathbolt", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(mi, mat)
EAL.save_loaded_asset(mi, False)
mesh.set_material(0, mi)
EAL.save_loaded_asset(mesh, False)

# --- projectile Blueprint: assets only ---
bp = unreal.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
L.log("BP before: mesh %s material %s scale %s radius %s" % (cdo.get_editor_property("visual_mesh"),
      cdo.get_editor_property("visual_material"), cdo.get_editor_property("visual_scale"), cdo.get_editor_property("collision_radius")))
cdo.set_editor_property("visual_mesh", mesh)
cdo.set_editor_property("visual_material", mi)
cdo.set_editor_property("visual_scale", unreal.Vector(1, 1, 1))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BOLT assets done: %s, %s, %s on %s" % (mesh.get_path_name(), mi.get_path_name(), tex.get_path_name(), BP))
