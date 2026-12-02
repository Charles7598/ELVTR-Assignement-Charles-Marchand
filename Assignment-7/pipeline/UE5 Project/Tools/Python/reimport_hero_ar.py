"""Re-imports SKM_Hero_AR from an FBX onto the existing SK_Hero_AR skeleton (mesh and weights only; the IK rig,
retargeter, physics asset and material stay). Editor tooling only.
usage: run_ue_python.ps1 -Script reimport_hero_ar.py -ScriptArgs "<fbx>"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

DIR = "/Game/DarkTouch/Characters/Hero"
fbx = sys.argv[1]
mesh = unreal.load_asset(DIR + "/SKM_Hero_AR")
mi = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
pa = mesh.get_editor_property("physics_asset")
L.use_legacy_fbx()
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", False)
opts.set_editor_property("skeleton", unreal.load_asset(DIR + "/SK_Hero_AR"))
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
task = unreal.AssetImportTask()
task.set_editor_property("filename", fbx)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SKM_Hero_AR")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SKM_Hero_AR")
slots = mesh.get_editor_property("materials")
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mi, material_slot_name=s.get_editor_property("material_slot_name")) for s in slots])
if pa:
    mesh.set_editor_property("physics_asset", pa)
unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
b = mesh.get_bounds()
L.log("REIMPORT SKM_Hero_AR skeleton %s slots %d material %s physics %s extent %s" % (
    mesh.get_editor_property("skeleton").get_name(), len(slots), mi.get_name() if mi else None,
    pa.get_name() if pa else None, b.box_extent))
