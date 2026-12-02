"""Guard rigged by AccuRIG (designer, 2026-11-10), set up like the Hero: own skeleton, posed from Manny at runtime.
Editor tooling only.
  - imports the Meshy textures (Art/Characters/Guard_AccuRIG/T_Guard_*.png) as T_Guard_AR_*, MI_Guard_AR = MI_Guard with them
  - imports Art/Characters/Guard_AccuRIG/SKM_Guard_AccuRIG.fbx as SKM_Guard_AR with its OWN skeleton (SK_Guard_AR)
  - IK_Guard_AR: the retarget chains of IK_Manny_Retarget (AccuRIG uses the Unreal bone names)
  - RTG_Manny_to_Guard: Manny -> Guard, chains auto-mapped, Guard retarget pose aligned to Manny's, pelvis/root ops set
  - BP_DTEnemy_Guard: BodyMesh = SKM_Manny_Simple (runs the animation, hidden), VisualBodyMesh = SKM_Guard_AR,
    VisualRetargeter = RTG_Manny_to_Guard. Prints the previous values first (to restore them).
The old Guard (SKM_Guard, MI_Guard) is not touched.
usage: run_ue_python.ps1 -Script make_guard_ar.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
import hero_rtg_bones

SRC = "E:/GitHub/BB/DarkTouch/Art/Characters/Guard_AccuRIG"
FBX = SRC + "/SKM_Guard_AccuRIG.fbx"
DIR = "/Game/DarkTouch/Characters/Guard"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.ensure_dir(DIR)

# textures
textures = {}
for key, srgb in (("BaseColor", True), ("Metallic", False), ("Normal", False), ("Roughness", False)):
    name = "T_Guard_AR_" + key
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", SRC + "/T_Guard_" + key + ".png")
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

MI = DIR + "/MI_Guard_AR"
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
task = unreal.AssetImportTask()
task.set_editor_property("filename", FBX)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "SKM_Guard_AR")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("options", opts)
tools.import_asset_tasks([task])
mesh = unreal.load_asset(DIR + "/SKM_Guard_AR")
if mesh is None:
    raise RuntimeError("SKM_Guard_AR import failed")
skel = mesh.get_editor_property("skeleton")
if skel.get_name() != "SK_Guard_AR":
    EAL.rename_asset(skel.get_path_name().split(".")[0], DIR + "/SK_Guard_AR")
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
L.log("SKM_Guard_AR: skeleton %s, slots %d, physics %s, bounds extent %s origin %s" % (
    skel.get_path_name(), len(slots), pa.get_name() if pa else None, b.box_extent, b.origin))


def make(name, cls, factory):
    p = DIR + "/" + name
    if EAL.does_asset_exist(p):
        EAL.delete_asset(p)
    return tools.create_asset(name, DIR, cls, factory)


# IK rig: same chains as Manny's (same bone names)
manny_rig = unreal.load_asset(L.MANNY_RIG)
mrc = unreal.IKRigController.get_controller(manny_rig)
rig = make("IK_Guard_AR", unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
rc = unreal.IKRigController.get_controller(rig)
rc.set_skeletal_mesh(mesh)
rc.set_retarget_root(mrc.get_retarget_root())
for c in mrc.get_retarget_chains():
    rc.add_retarget_chain(c.get_editor_property("chain_name"), c.get_editor_property("start_bone").get_editor_property("bone_name"),
                          c.get_editor_property("end_bone").get_editor_property("bone_name"), "")
L.log("IK_Guard_AR root %s chains %d" % (rc.get_retarget_root(), len(rc.get_retarget_chains())))
EAL.save_loaded_asset(rig, False)

rtg = make("RTG_Manny_to_Guard", unreal.IKRetargeter, unreal.IKRetargetFactory())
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
L.log("RTG ops %d: %s" % (ctl.get_num_retarget_ops(), [str(ctl.get_op_name(i)) for i in range(ctl.get_num_retarget_ops())]))
hero_rtg_bones.set_bones(rtg)

# Blueprint
bp = unreal.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
name = lambda o: o.get_path_name() if o else None
show = lambda when: L.log("%s BodyMesh %s VisualBodyMesh %s VisualRetargeter %s" % (when,
    name(cdo.get_editor_property("BodyMesh")), name(cdo.get_editor_property("VisualBodyMesh")), name(cdo.get_editor_property("VisualRetargeter"))))
show("BEFORE")
cdo.set_editor_property("BodyMesh", L.load_asset(L.MANNY_MESH))
cdo.set_editor_property("VisualRetargeter", rtg)  # before the mesh: a mesh without retargeter logs an error
cdo.set_editor_property("VisualBodyMesh", mesh)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
show("AFTER")
L.log("DONE make_guard_ar")
