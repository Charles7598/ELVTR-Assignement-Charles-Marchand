"""Hero rigged by AccuRIG (designer, 2026-11-02: Meshy v3 model, AccuRIG rig, own skeleton). Editor tooling only.
  - imports the Meshy v3 textures as T_Hero_v3_*, MI_Hero_v3 = MI_Hero with them
  - imports Art/Characters/Hero_AccuRIG/SKM_Hero_AccuRIG.fbx as SKM_Hero_AR with its OWN skeleton (SK_Hero_AR)
  - IK_Hero_AR: retarget chains with the same names as IK_Manny_Retarget (AccuRIG uses the Unreal bone names)
  - RTG_Manny_to_Hero: Manny -> Hero, chains auto-mapped, Hero retarget pose aligned to Manny's
The old Hero (SKM_Hero, MI_Hero) is not touched.
usage: run_ue_python.ps1 -Script make_hero_ar.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ART = "E:/GitHub/BB/DarkTouch/Art/Characters"
FBX = ART + "/Hero_AccuRIG/SKM_Hero_AccuRIG.fbx"
TEX_SRC = ART + "/Hero_Meshy_v3/Meshy_AI__1102125424_texture"
DIR = "/Game/DarkTouch/Characters/Hero"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.ensure_dir(DIR)

# textures
TEX = {"BaseColor": ("", True), "Metallic": ("_metallic", False), "Normal": ("_normal", False), "Roughness": ("_roughness", False)}
textures = {}
for key, (suffix, srgb) in TEX.items():
    name = "T_Hero_v3_" + key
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
    L.log("texture %s %sx%s" % (name, t.blueprint_get_size_x(), t.blueprint_get_size_y()))

MI = DIR + "/MI_Hero_v3"
if not EAL.does_asset_exist(MI):
    EAL.duplicate_asset("/Game/DarkTouch/Characters/MI_Hero", MI)
mi = unreal.load_asset(MI)
for key, t in textures.items():
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, key, t)
EAL.save_loaded_asset(mi, False)

# mesh, own skeleton
L.use_legacy_fbx()
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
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
if mesh is None:
    raise RuntimeError("SKM_Hero_AR import failed")
skel = mesh.get_editor_property("skeleton")
if skel.get_name() != "SK_Hero_AR":
    EAL.rename_asset(skel.get_path_name().split(".")[0], DIR + "/SK_Hero_AR")
    skel = mesh.get_editor_property("skeleton")
slots = mesh.get_editor_property("materials")
mesh.set_editor_property("materials", [
    unreal.SkeletalMaterial(material_interface=mi, material_slot_name=s.get_editor_property("material_slot_name")) for s in slots])
EAL.save_loaded_asset(mesh, False)
EAL.save_loaded_asset(skel, False)
pa = mesh.get_editor_property("physics_asset")
if pa:
    EAL.save_loaded_asset(pa, False)
b = mesh.get_bounds()
L.log("SKM_Hero_AR: skeleton %s, bones %d, slots %d, physics %s, bounds extent %s origin %s" % (
    skel.get_path_name(), len(skel.get_editor_property("bone_tree")) if hasattr(skel, "bone_tree") else -1, len(slots),
    pa.get_name() if pa else None, b.box_extent, b.origin))


# IK rig: same chains as Manny's (same bone names)
def make(name, cls, factory):
    p = DIR + "/" + name
    if EAL.does_asset_exist(p):
        EAL.delete_asset(p)
    return tools.create_asset(name, DIR, cls, factory)


manny_rig = unreal.load_asset(L.MANNY_RIG)
mrc = unreal.IKRigController.get_controller(manny_rig)
rig = make("IK_Hero_AR", unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
rc = unreal.IKRigController.get_controller(rig)
rc.set_skeletal_mesh(mesh)
rc.set_retarget_root(mrc.get_retarget_root())
for c in mrc.get_retarget_chains():
    n = c.get_editor_property("chain_name")
    s = c.get_editor_property("start_bone").get_editor_property("bone_name")
    e = c.get_editor_property("end_bone").get_editor_property("bone_name")
    rc.add_retarget_chain(n, s, e, "")
L.log("IK_Hero_AR root %s chains %d" % (rc.get_retarget_root(), len(rc.get_retarget_chains())))
EAL.save_loaded_asset(rig, False)

rtg = make("RTG_Manny_to_Hero", unreal.IKRetargeter, unreal.IKRetargetFactory())
ctl = unreal.IKRetargeterController.get_controller(rtg)
L.log("RTG ops before %d" % ctl.get_num_retarget_ops())
if ctl.get_num_retarget_ops() == 0:
    ctl.add_default_ops()
ctl.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, manny_rig)
ctl.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, rig)
ctl.assign_ik_rig_to_all_ops(unreal.RetargetSourceOrTarget.TARGET, rig)
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, unreal.load_asset(L.MANNY_MESH))
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, mesh)
ctl.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
ctl.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
L.log("RTG ops %d: %s" % (ctl.get_num_retarget_ops(), [str(ctl.get_op_name(i)) for i in range(ctl.get_num_retarget_ops())]))
import hero_rtg_bones
hero_rtg_bones.set_bones(rtg)
L.log("DONE make_hero_ar")
