"""Hero v4 cloak fringes as Chaos Cloth (designer 2026-11-02, W1-ANIM-60). Editor tooling only.
Re-imports SKM_Hero_AR from Art/Characters/Hero_AccuRIG/SKM_Hero_AccuRIG_v4_cloth.fbx (Tools/Blender/hero_v3/
cloak_fringe.py: mantle in its own "Cloak" slot, fringe mask in the vertex colour red channel) onto SK_Hero_AR, keeps
MI_Hero_v4 on every slot, then builds the cloth "Cloak" from that section with ClothToolsLibrary (GameSystems/ClothTools):
red 0 = pinned to the skin, red 255 = may move MAX_CM away. No colliders (the arm capsules blew the old cloak up).
usage: run_ue_python.ps1 -Script make_hero_cloak_cloth.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

FBX = "E:/GitHub/BB/DarkTouch/Art/Characters/Hero_AccuRIG/SKM_Hero_AccuRIG_v4_cloth.fbx"
DIR = "/Game/DarkTouch/Characters/Hero"
MAX_CM = 25.0  # PLACEHOLDER: how far the fringe tips may swing (12 was too subtle, designer 2026-11-02); tune on the Max Distance mask
EAL = unreal.EditorAssetLibrary
mi = unreal.load_asset(DIR + "/MI_Hero_v4")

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
opts.get_editor_property("skeletal_mesh_import_data").set_editor_property(
    "vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
task = unreal.AssetImportTask()
task.set_editor_property("filename", FBX)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SKM_Hero_AR")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SKM_Hero_AR")


def assign_materials():
    mesh.set_editor_property("materials", [
        unreal.SkeletalMaterial(material_interface=mi, material_slot_name=s.get_editor_property("material_slot_name"))
        for s in mesh.get_editor_property("materials")])


assign_materials()
slots = [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("materials")]
subsys = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
cloak_slot = next(i for i, n in enumerate(slots) if n.lower().startswith("cloak"))
sections = subsys.get_num_sections(mesh, 0)
cloak_section = next(s for s in range(sections) if subsys.get_lod_material_slot(mesh, 0, s) == cloak_slot)
L.log("CLOTH slots %s, sections %d, cloak section %d" % (slots, sections, cloak_section))

res = unreal.ClothToolsLibrary.create_cloth_from_section(mesh, 0, cloak_section, "Cloak", None, MAX_CM)
if res is None:  # Python returns None when the function returns false (see LogClothTools for the reason)
    raise RuntimeError("create_cloth_from_section failed: the cloak cloth was not (re)built")
cloths = mesh.get_editor_property("mesh_clothing_assets")
L.log("CLOTH result %r, clothing assets %s" % (res, [c.get_name() for c in cloths]))
if not cloths:
    raise RuntimeError("no clothing asset created: %r" % (res,))
cloths[0].set_editor_property("physics_asset", None)
assign_materials()  # the cloth build resets the slot materials
EAL.save_loaded_asset(mesh, False)
L.log("CLOTH saved, materials %s" % [s.get_editor_property("material_interface").get_name()
                                     for s in mesh.get_editor_property("materials")])

# Chaos cloth feel (designer 2026-11-02: "the tips move with gravity, not the rest"), set on
# SKM_Hero_AR:Cloak.ChaosClothConfig through the editor (ObjectTools.set_properties: most of these are not exposed to
# Python) and saved in the asset. Re-apply them after running this script. The max distance mask already pins the mantle;
# these let the free tips hang and swing softly instead of following the motion stiffly.
CHAOS_CONFIG = {"BendingStiffnessWeighted": (0.1, 0.1), "DampingCoefficient": 0.03, "LocalDampingCoefficient": 0.05,
                "GravityScale": 1.0, "AnimDriveStiffness": (0.0, 0.0), "AnimDriveDamping": (0.0, 0.0),
                "LinearVelocityScale": (0.75, 0.75, 0.75), "AngularVelocityScale": 0.75, "FictitiousAngularScale": 1.0,
                "Drag": (0.1, 0.1), "Lift": (0.0, 0.0)}  # second pass, "je ne vois rien bouger" (2026-11-02)
L.log("CLOTH apply in the editor on %s: %s" % (cloths[0].get_path_name() + ".ChaosClothConfig", CHAOS_CONFIG))
