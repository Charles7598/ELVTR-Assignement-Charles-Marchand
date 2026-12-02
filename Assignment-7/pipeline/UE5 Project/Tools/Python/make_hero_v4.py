"""Hero v4 (designer 2026-11-02: Meshy v4 model with a short mantle, rigged by the designer in AccuRIG). Editor tooling only.
  - imports the Meshy v4 textures as T_Hero_v4_*, MI_Hero_v4 = MI_Hero_v3 with them
  - re-imports SKM_Hero_AR from Art/Characters/Hero_AccuRIG/SKM_Hero_AccuRIG_v4.fbx onto SK_Hero_AR (same AccuRIG
    bone names and hierarchy); the IK rig, retargeter and Blueprint keep pointing at SKM_Hero_AR
  - the physics asset is rebuilt for the new proportions
Then run hero_rtg_pose.py align (the rest pose changed).
usage: run_ue_python.ps1 -Script make_hero_v4.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ART = "E:/GitHub/BB/DarkTouch/Art/Characters"
FBX = ART + "/Hero_AccuRIG/SKM_Hero_AccuRIG_v4.fbx"
TEX_SRC = ART + "/Hero_Meshy_v4/Meshy_AI__1102160129_texture"
DIR = "/Game/DarkTouch/Characters/Hero"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

TEX = {"BaseColor": ("", True), "Metallic": ("_metallic", False), "Normal": ("_normal", False), "Roughness": ("_roughness", False)}
textures = {}
for key, (suffix, srgb) in TEX.items():
    name = "T_Hero_v4_" + key
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", TEX_SRC + suffix + ".png")
    task.set_editor_property("destination_path", DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    tools.import_asset_tasks([task])
    t = unreal.load_asset(DIR + "/" + name)
    t.set_editor_property("srgb", srgb)
    if key == "Normal":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif not srgb:
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_loaded_asset(t, False)
    textures[key] = t
MI = DIR + "/MI_Hero_v4"
if not EAL.does_asset_exist(MI):
    EAL.duplicate_asset(DIR + "/MI_Hero_v3", MI)
mi = unreal.load_asset(MI)
for key, t in textures.items():
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, key, t)
EAL.save_loaded_asset(mi, False)
L.log("V4 textures %s, %s" % (sorted(textures), mi.get_name()))

old_pa = DIR + "/SKM_Hero_AR_PhysicsAsset"
if EAL.does_asset_exist(old_pa):
    EAL.delete_asset(old_pa)
L.use_legacy_fbx()
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
opts.set_editor_property("skeleton", unreal.load_asset(DIR + "/SK_Hero_AR"))
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
task = unreal.AssetImportTask()
task.set_editor_property("filename", FBX)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SKM_Hero_AR")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
tools.import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SKM_Hero_AR")
slots = mesh.get_editor_property("materials")
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mi, material_slot_name=s.get_editor_property("material_slot_name")) for s in slots])
EAL.save_loaded_asset(mesh, False)
pa = mesh.get_editor_property("physics_asset")
if pa:
    EAL.save_loaded_asset(pa, False)
b = mesh.get_bounds()
L.log("V4 SKM_Hero_AR skeleton %s slots %d material %s physics %s extent %s" % (
    mesh.get_editor_property("skeleton").get_name(), len(slots), mi.get_name(), pa.get_name() if pa else None, b.box_extent))
