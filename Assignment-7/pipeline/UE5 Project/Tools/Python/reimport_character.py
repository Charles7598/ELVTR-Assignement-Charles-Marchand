"""Re-imports a character skeletal mesh in place (same asset, so Blueprints keep their reference) from a centimetre FBX
made by Tools/Blender/export_cm.py, on the UE5 Mannequin skeleton, and puts its material slots back.
Editor tooling only (skeleton audit 2026-11-02, W1-ANIM-55).
usage: run_ue_python.ps1 -Script reimport_character.py -ScriptArgs "<fbx> <asset path>"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

fbx, path = sys.argv[1], sys.argv[2]
L.use_legacy_fbx()
old = unreal.load_asset(path)
if old is None:
    raise RuntimeError("missing " + path)
mats = [m.get_editor_property("material_interface") for m in old.get_editor_property("materials")]

opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", False)
opts.set_editor_property("skeleton", unreal.load_asset(L.MANNY_SKELETON))
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
task = unreal.AssetImportTask()
task.set_editor_property("filename", fbx)
task.set_editor_property("destination_path", path.rsplit("/", 1)[0])
task.set_editor_property("destination_name", path.rsplit("/", 1)[1])
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

mesh = unreal.load_asset(path)
slots = mesh.get_editor_property("materials")
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mats[min(i, len(mats) - 1)] if mats else None,
                            material_slot_name=s.get_editor_property("material_slot_name"))
    for i, s in enumerate(slots)])
unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
L.log("reimported %s slots=%d materials=%s" % (path, len(slots), [m.get_name() if m else None for m in mats]))
