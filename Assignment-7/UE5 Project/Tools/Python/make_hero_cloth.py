"""Imports the single Hero mesh, body + cursed arm (Tools/Blender/hero_cloak_cloth.py), and makes its cloak Chaos Cloth
(designer, W1-ANIM-52; one mesh instead of body + arm, 2026-11-02). Editor tooling only; the cloth itself is built by
ClothToolsLibrary (GameSystems/ClothTools).
  /Game/DarkTouch/Characters/SKM_Hero (+ _PhysicsAsset): slots Body, Cloak, Arm = MI_Hero,
  section "Cloak" -> cloth "Cloak", max distance from the vertex colour red channel (MAX_CM at 255)
usage: run_ue_python.ps1 -Script make_hero_cloth.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

FBX = "E:/GitHub/BB/DarkTouch/Art/Characters/SKM_Hero.fbx"
DIR, NAME = "/Game/DarkTouch/Characters", "SKM_Hero"
MATERIAL = "/Game/DarkTouch/Characters/MI_Hero"
MAX_CM = 30.0  # same value as hero_cloak_cloth.py

L.use_legacy_fbx()
path = DIR + "/" + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    unreal.EditorAssetLibrary.delete_asset(path)
    if unreal.EditorAssetLibrary.does_asset_exist(path + "_PhysicsAsset"):
        unreal.EditorAssetLibrary.delete_asset(path + "_PhysicsAsset")

opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
opts.set_editor_property("skeleton", unreal.load_asset(L.MANNY_SKELETON))
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
sk = opts.get_editor_property("skeletal_mesh_import_data")
sk.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
task = unreal.AssetImportTask()
task.set_editor_property("filename", FBX)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", NAME)
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

mesh = unreal.load_asset(path)
if mesh is None:
    raise RuntimeError("import failed: " + path)
mi = unreal.load_asset(MATERIAL)
mats = mesh.get_editor_property("materials")
for m in mats:
    m.set_editor_property("material_interface", mi)
mesh.set_editor_property("materials", mats)
L.log("slots %s" % [str(m.get_editor_property("material_slot_name")) for m in mats])

subsys = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
cloak_slot = next(i for i, m in enumerate(mats) if str(m.get_editor_property("material_slot_name")).lower().startswith("cloak"))
sections = subsys.get_num_sections(mesh, 0)
cloak_section = next(s for s in range(sections) if subsys.get_lod_material_slot(mesh, 0, s) == cloak_slot)
L.log("sections=%d cloak slot=%d section=%d" % (sections, cloak_slot, cloak_section))

physics = mesh.get_editor_property("physics_asset")
# No cloth colliders: the auto-generated arm capsules overlap the strips at rest and blew the cloak up like wings
# (PIE, 2026-11-01). The max distance mask alone keeps the strips near the body.
res = unreal.ClothToolsLibrary.create_cloth_from_section(mesh, 0, cloak_section, "Cloak", None, MAX_CM)
cloths = mesh.get_editor_property("mesh_clothing_assets")
L.log("cloth result=%r clothing assets=%s" % (res, [c.get_name() for c in cloths]))
if not cloths:
    raise RuntimeError("no clothing asset created: %r" % (res,))
cloths[0].set_editor_property("physics_asset", None)

# Chaos cloth feel, tuned in PIE (2026-11-01). PLACEHOLDER values for the designer to tweak on the cloth config
# (Clothing data > Cloak > Cloth Configs). The player falls at up to 5500 cm/s and runs at 640: little inherited
# velocity, no lift, a soft pull to the pose. Most of these properties are not exposed to Python: once this script has
# run, apply them in the editor (ObjectTools.set_properties on the ChaosClothConfig sub-object), then save the mesh.
CHAOS_CONFIG = {"Density": 0.5, "LinearVelocityScale": (0.25, 0.25, 0.1), "AngularVelocityScale": 0.5,
                "FictitiousAngularScale": 0.5, "DampingCoefficient": 0.05, "LocalDampingCoefficient": 0.1,
                "CollisionThickness": 2.0, "Lift": 0.0, "Drag": 0.02, "AnimDriveStiffness": 0.12}
L.log("apply in the editor on %s: %s" % (cloths[0].get_path_name(), CHAOS_CONFIG))

# the cloth build resets the slot materials (2026-11-02): assign MI_Hero again, as new structs
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mi, material_slot_name=m.get_editor_property("material_slot_name"))
    for m in mesh.get_editor_property("materials")])
L.log("materials %s" % [m.get_editor_property("material_interface").get_name() if m.get_editor_property("material_interface") else None
                        for m in mesh.get_editor_property("materials")])
unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
if physics:
    unreal.EditorAssetLibrary.save_loaded_asset(physics, False)
L.log("saved " + path)
