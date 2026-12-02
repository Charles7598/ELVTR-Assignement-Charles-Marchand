"""Hero v2 in Unreal (designer, 2026-11-02: clean restart from the new Meshy model). Editor tooling only.
  - deletes the old Hero skeletal meshes (SKM_Hero, SKM_Hero_Arm, SKM_Hero_Body, SKM_Hero_Body_CloakFix,
    SKM_Hero_Body_Cloth and their physics assets) - designer's go, 2026-11-02
  - imports the four Meshy textures as T_Hero_v2_* (normal map compression, data maps linear)
  - imports Art/Characters/SKM_Hero.fbx (rigged by Tools/Blender/hero_v2) onto the UE5 Mannequin skeleton, with a
    physics asset, no cloth
  - MI_Hero takes the new textures; SKM_Hero's slot takes MI_Hero; BP_DTPlayerCharacter.BodyMesh = SKM_Hero
usage: run_ue_python.ps1 -Script make_hero_v2.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ART = "E:/GitHub/BB/DarkTouch/Art/Characters"
SRC = ART + "/Hero_Meshy_v2/Meshy_AI_The_Umbral_Warden_1102022951_texture_fbx/Meshy_AI_The_Umbral_Warden_1102022951_texture"
DIR = "/Game/DarkTouch/Characters"
OLD = ["SKM_Hero", "SKM_Hero_Arm", "SKM_Hero_Body", "SKM_Hero_Body_CloakFix", "SKM_Hero_Body_Cloth"]
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

for n in OLD:
    for p in (DIR + "/" + n, DIR + "/" + n + "_PhysicsAsset"):
        if EAL.does_asset_exist(p):
            ok = EAL.delete_asset(p)
            L.log("deleted %s: %s" % (p, ok))

# textures
TEX = {"BaseColor": ("", True), "Metallic": ("_metallic", False), "Normal": ("_normal", False), "Roughness": ("_roughness", False)}
textures = {}
for key, (suffix, srgb) in TEX.items():
    name = "T_Hero_v2_" + key
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", SRC + suffix + ".png")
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
    L.log("texture %s %sx%s srgb=%s" % (name, t.blueprint_get_size_x(), t.blueprint_get_size_y(), srgb))

# mesh
L.use_legacy_fbx()
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
opts.set_editor_property("skeleton", unreal.load_asset(L.MANNY_SKELETON))
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
task = unreal.AssetImportTask()
task.set_editor_property("filename", ART + "/SKM_Hero.fbx")
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SKM_Hero")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
tools.import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SKM_Hero")
if mesh is None:
    raise RuntimeError("SKM_Hero import failed")

mi = unreal.load_asset(DIR + "/MI_Hero")
for key, t in textures.items():
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, key, t)
EAL.save_loaded_asset(mi, False)
slots = mesh.get_editor_property("materials")
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mi, material_slot_name=s.get_editor_property("material_slot_name"))
    for s in slots])
EAL.save_loaded_asset(mesh, False)
pa = mesh.get_editor_property("physics_asset")
if pa:
    EAL.save_loaded_asset(pa, False)
L.log("SKM_Hero: skeleton %s, slots %s, physics %s" % (
    mesh.get_editor_property("skeleton").get_name(), [str(s.get_editor_property("material_slot_name")) for s in slots],
    pa.get_name() if pa else None))

bp = unreal.load_asset("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter")
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("BodyMesh", mesh)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BP_DTPlayerCharacter.BodyMesh = %s" % cdo.get_editor_property("BodyMesh").get_name())
