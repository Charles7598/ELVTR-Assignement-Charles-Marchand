"""A character rigged by AccuRIG, set up like the Guard and the Hero: own skeleton, posed from Manny at runtime.
Generic version of make_guard_ar.py (Rogue, designer 2026-11-12). Editor tooling only.
  - imports Art/Characters/<Name>_AccuRIG/T_<Name>_<BaseColor|Metallic|Normal|Roughness>.(png|jpg) as T_<Name>_AR_*,
    MI_<Name>_AR = a copy of MI_Guard with them
  - imports Art/Characters/<Name>_AccuRIG/SKM_<Name>_AccuRIG.fbx as SKM_<Name>_AR with its OWN skeleton (SK_<Name>_AR)
  - IK_<Name>_AR: the retarget chains of IK_Manny_Retarget (AccuRIG uses the Unreal bone names)
  - RTG_Manny_to_<Name>: Manny -> <Name>, chains auto-mapped, retarget pose aligned to Manny's, pelvis/root ops set
No Blueprint is touched (the enemy Blueprint comes with its gameplay).
usage: run_ue_python.ps1 -Script make_char_ar.py -ScriptArgs "Rogue"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
import hero_rtg_bones

NAME = sys.argv[1]
SRC = "E:/GitHub/BB/DarkTouch/Art/Characters/%s_AccuRIG" % NAME
FBX = "%s/SKM_%s_AccuRIG.fbx" % (SRC, NAME)
DIR = "/Game/DarkTouch/Characters/" + NAME
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.ensure_dir(DIR)


def import_file(filename, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    return unreal.load_asset(DIR + "/" + name)


# textures
textures = {}
for key, srgb in (("BaseColor", True), ("Metallic", False), ("Normal", False), ("Roughness", False)):
    path = next((p for p in ("%s/T_%s_%s%s" % (SRC, NAME, key, e) for e in (".png", ".jpg")) if os.path.exists(p)), None)
    if not path:
        raise RuntimeError("missing texture T_%s_%s in %s" % (NAME, key, SRC))
    t = import_file(path, "T_%s_AR_%s" % (NAME, key))
    t.set_editor_property("srgb", srgb)
    if key == "Normal":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif not srgb:
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_loaded_asset(t, False)
    textures[key] = t
    L.log("texture %s %sx%s" % (t.get_name(), t.blueprint_get_size_x(), t.blueprint_get_size_y()))

MI = "%s/MI_%s_AR" % (DIR, NAME)
if not EAL.does_asset_exist(MI):
    EAL.duplicate_asset("/Game/DarkTouch/Characters/MI_Guard", MI)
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
mesh = import_file(FBX, "SKM_%s_AR" % NAME, opts)
if mesh is None:
    raise RuntimeError("SKM_%s_AR import failed" % NAME)
skel = mesh.get_editor_property("skeleton")
if skel.get_name() != "SK_%s_AR" % NAME:
    EAL.rename_asset(skel.get_path_name().split(".")[0], "%s/SK_%s_AR" % (DIR, NAME))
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
L.log("SKM_%s_AR: skeleton %s, slots %d, physics %s, bounds extent %s origin %s" % (
    NAME, skel.get_path_name(), len(slots), pa.get_name() if pa else None, b.box_extent, b.origin))


def make(name, cls, factory):
    p = DIR + "/" + name
    if EAL.does_asset_exist(p):
        EAL.delete_asset(p)
    return tools.create_asset(name, DIR, cls, factory)


# IK rig: same chains as Manny's (same bone names)
manny_rig = unreal.load_asset(L.MANNY_RIG)
mrc = unreal.IKRigController.get_controller(manny_rig)
rig = make("IK_%s_AR" % NAME, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
rc = unreal.IKRigController.get_controller(rig)
rc.set_skeletal_mesh(mesh)
rc.set_retarget_root(mrc.get_retarget_root())
for c in mrc.get_retarget_chains():
    rc.add_retarget_chain(c.get_editor_property("chain_name"), c.get_editor_property("start_bone").get_editor_property("bone_name"),
                          c.get_editor_property("end_bone").get_editor_property("bone_name"), "")
L.log("IK_%s_AR root %s chains %d" % (NAME, rc.get_retarget_root(), len(rc.get_retarget_chains())))
EAL.save_loaded_asset(rig, False)

rtg = make("RTG_Manny_to_" + NAME, unreal.IKRetargeter, unreal.IKRetargetFactory())
ctl = unreal.IKRetargeterController.get_controller(rtg)
if ctl.get_num_retarget_ops() == 0:
    ctl.add_default_ops()
ctl.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, manny_rig)
ctl.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, rig)
ctl.assign_ik_rig_to_all_ops(unreal.RetargetSourceOrTarget.TARGET, rig)
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, unreal.load_asset(L.MANNY_MESH))
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, mesh)
ctl.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
ctl.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
# A bull's neck leans forward: aligned to Manny's upright neck (-60 deg on the Tank, -16 on the Guard) the head looks up
# and the muzzle stretches in every animation (designer, 2026-11-12). Past NECK_ALIGN_LIMIT the neck and head keep the
# character's own pose.
NECK_ALIGN_LIMIT = 30.0
T = unreal.RetargetSourceOrTarget.TARGET
neck = ctl.get_rotation_offset_for_retarget_pose_bone("neck_01", T).rotator()
neck_angle = max(abs(neck.roll), abs(neck.pitch), abs(neck.yaw))
if neck_angle > NECK_ALIGN_LIMIT:
    ctl.reset_retarget_pose(ctl.get_current_retarget_pose_name(T), ["neck_01", "neck_02", "head"], T)
L.log("RTG neck_01 auto-align %.1f deg%s" % (neck_angle, " -> reset to the character's own pose" if neck_angle > NECK_ALIGN_LIMIT else ""))
L.log("RTG ops %d: %s" % (ctl.get_num_retarget_ops(), [str(ctl.get_op_name(i)) for i in range(ctl.get_num_retarget_ops())]))
hero_rtg_bones.set_bones(rtg)
EAL.save_loaded_asset(rtg, False)
L.log("DONE make_char_ar " + NAME)
