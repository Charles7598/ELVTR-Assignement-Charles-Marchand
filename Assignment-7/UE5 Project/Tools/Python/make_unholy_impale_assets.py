"""Unholy Impale spear look, v1 (designer 2026-11-08). Editor tooling only.
Imports SourceArt/VFX/UnholyImpale/SM_UnholyImpale.fbx (Tools/Blender/vfx/make_unholy_impale.py) into
/Game/DarkTouch/VFX/UnholyImpale, makes MI_UnholyImpale (child of M_Deathbolt, green like the reference image) and sets
BP_DTProjectile_Impale and DA_SpellEffect_UnholyImpale: spear mesh, Deathbolt trail, formed above the right shoulder,
planted halfway for 10 s, then shrunk and destroyed. Every value can be changed afterwards in the two assets.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(PROJECT, "SourceArt", "VFX", "UnholyImpale", "SM_UnholyImpale.fbx").replace("\\", "/")
DIR = "/Game/DarkTouch/VFX/UnholyImpale"
BP = "/Game/DarkTouch/Blueprints/BP_DTProjectile_Impale"
BOLT_BP = "/Game/DarkTouch/Blueprints/BP_DTProjectile"
EFFECT = "/Game/DarkTouch/Data/DA_SpellEffect_UnholyImpale"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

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
if EAL.does_asset_exist(DIR + "/SM_UnholyImpale"):
    EAL.delete_asset(DIR + "/SM_UnholyImpale")
task = unreal.AssetImportTask()
task.set_editor_property("filename", SRC)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SM_UnholyImpale")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opt)
TOOLS.import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SM_UnholyImpale")
if mesh is None:
    raise RuntimeError("import failed: " + SRC)
b = mesh.get_bounding_box()
L.log("SPEAR mesh bounds min %s max %s" % (b.min, b.max))

# --- material: the Deathbolt material, in the green of the reference image ---
mi_path = DIR + "/MI_UnholyImpale"
if EAL.does_asset_exist(mi_path):
    mi = unreal.load_asset(mi_path)
else:
    mi = TOOLS.create_asset("MI_UnholyImpale", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(mi, unreal.load_asset("/Game/DarkTouch/VFX/Deathbolt/M_Deathbolt"))
MEL.set_material_instance_vector_parameter_value(mi, "GlowColor", unreal.LinearColor(0.02, 0.42, 0.07, 1.0))
MEL.set_material_instance_vector_parameter_value(mi, "TipColor", unreal.LinearColor(0.55, 1.0, 0.6, 1.0))
MEL.set_material_instance_vector_parameter_value(mi, "BodyColor", unreal.LinearColor(0.010, 0.008, 0.016, 1.0))
MEL.set_material_instance_scalar_parameter_value(mi, "VeinTiling", 3.0)
MEL.set_material_instance_scalar_parameter_value(mi, "VeinIntensity", 2.5)
MEL.set_material_instance_scalar_parameter_value(mi, "FresnelIntensity", 0.6)
MEL.set_material_instance_scalar_parameter_value(mi, "BarbIntensity", 1.2)
MEL.set_material_instance_scalar_parameter_value(mi, "TipPower", 12.0)
MEL.set_material_instance_scalar_parameter_value(mi, "TipIntensity", 4.0)
MEL.update_material_instance(mi)
EAL.save_loaded_asset(mi, False)
mesh.set_material(0, mi)
EAL.save_loaded_asset(mesh, False)

# --- projectile Blueprint: assets and values only ---
bp = unreal.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
bolt = unreal.get_default_object(unreal.load_asset(BOLT_BP).generated_class())
cdo.set_editor_property("visual_mesh", mesh)
cdo.set_editor_property("visual_material", mi)
cdo.set_editor_property("visual_scale", unreal.Vector(1, 1, 1))
cdo.set_editor_property("trail_system", bolt.get_editor_property("trail_system"))
cdo.set_editor_property("impact_system", bolt.get_editor_property("impact_system"))
cdo.set_editor_property("trail_fade_time", bolt.get_editor_property("trail_fade_time"))
cdo.set_editor_property("collision_radius", 10.0)
cdo.set_editor_property("stick_on_impact", True)
cdo.set_editor_property("embed_fraction", 0.5)
cdo.set_editor_property("stuck_duration", 10.0)
cdo.set_editor_property("shrink_duration", 0.5)
cdo.set_editor_property("stuck_bone_name", "spine_03")
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)

# --- spell: where it forms ---
effect = unreal.load_asset(EFFECT)
effect.set_editor_property("forms_above_caster", True)
effect.set_editor_property("form_offset", unreal.Vector(35, 85, 75))
EAL.save_loaded_asset(effect, False)
L.log("SPEAR done: trail %s impact %s damage %s speed %s lifetime %s" % (cdo.get_editor_property("trail_system"),
      cdo.get_editor_property("impact_system"), effect.get_editor_property("damage"),
      effect.get_editor_property("projectile_speed"), effect.get_editor_property("projectile_lifetime")))
