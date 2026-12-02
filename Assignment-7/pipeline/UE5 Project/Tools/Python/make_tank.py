"""Tank armed and playable with the Guard's animations for now (designer, 2026-11-12). Editor tooling only. Re-runnable.
  - imports Art/Weapons/SM_Tank_Sword (textures T_Tank_Sword_*, unpacked from the FBX) and SM_Tank_Shield (Nanite,
    T_Tank_Shield_*) with MI_Tank_Sword / MI_Tank_Shield (M_Character)
  - places them from the Tank's bones (SKM_Tank_AR reference pose), like the Guard's: the sword's grip in the right
    palm, blade out of the thumb side; the curved tower shield on the left forearm, its convex face out
  - DA_Enemy_Tank: a copy of DA_Enemy_Guard (PLACEHOLDER: the Tank's numbers are not decided, it fights like a Guard),
    with DA_OverheadBar_Tank (the bar above its horns)
  - BP_DTEnemy_Tank: child of BP_DTEnemy_Guard (its idle, run, slashes, deaths, AI); only the body, the weapons and
    the definition change
usage: run_ue_python.ps1 -Script make_tank.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ROOT = "E:/GitHub/BB/DarkTouch"
WEAPON_DIR = "/Game/DarkTouch/Weapons"
DATA_DIR = "/Game/DarkTouch/Data"
BP_DIR = "/Game/DarkTouch/Blueprints"
TANK_MESH = "/Game/DarkTouch/Characters/Tank/SKM_Tank_AR"
TANK_RTG = "/Game/DarkTouch/Characters/Tank/RTG_Manny_to_Tank"
GUARD_BP = BP_DIR + "/BP_DTEnemy_Guard"
SWORD_GRIP_Z = 101.0        # cm: middle of the grip (crossguard top at 93, pommel from 108), the blade is below
# cm, shield space: decorated face on +Y, handle and straps on -Y (as the Guard's). Z = where the forearm crosses the
# shield: 85 (was 65, the middle) holds it 20 cm lower so it no longer hides the head (designer, 2026-11-12, W2-ANIM-08).
SHIELD_STRAP = unreal.Vector(0.0, -13.0, 85.0)
SHIELD_SCALE = 1.0          # 1.30 m tall, sized for the Tank
GRIP_ALONG_HAND = 0.75      # from the wrist (0) to the middle knuckle (1)
GRIP_INTO_PALM = 4.0        # cm toward the palm (the Tank's hand is bigger than the Guard's)
STRAP_ALONG_FOREARM = 0.6   # from the elbow (0) to the wrist (1)
BAR_HEIGHT = 185.0          # cm above the capsule centre: above the horns (the Guard's bar is at 125)
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.use_legacy_fbx()
L.ensure_dir(WEAPON_DIR)


def import_task(filename, dest_dir, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    return unreal.load_asset(dest_dir + "/" + name)


def import_weapon(stem, nanite):
    mi_path = WEAPON_DIR + "/MI_" + stem
    if not EAL.does_asset_exist(mi_path):
        mi = tools.create_asset("MI_" + stem, WEAPON_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", unreal.load_asset("/Game/DarkTouch/Characters/M_Character"))
    mi = unreal.load_asset(mi_path)
    for kind in ("BaseColor", "Metallic", "Normal", "Roughness"):
        path = next(p for p in ("%s/Art/Weapons/T_%s_%s.%s" % (ROOT, stem, kind, e) for e in ("png", "jpg")) if os.path.exists(p))
        t = import_task(path, WEAPON_DIR, "T_%s_%s" % (stem, kind))
        t.set_editor_property("srgb", kind == "BaseColor")
        if kind == "Normal":
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif kind != "BaseColor":
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        EAL.save_loaded_asset(t, False)
        unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, kind, t)
    EAL.save_loaded_asset(mi, False)
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.static_mesh_import_data.set_editor_property("combine_meshes", True)
    ui.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    ui.static_mesh_import_data.set_editor_property("import_uniform_scale", 100.0)  # the Blender FBX are in metres
    if EAL.does_asset_exist(WEAPON_DIR + "/SM_" + stem):  # a re-import would keep the old import scale
        EAL.delete_asset(WEAPON_DIR + "/SM_" + stem)
    mesh = import_task("%s/Art/Weapons/SM_%s.fbx" % (ROOT, stem), WEAPON_DIR, "SM_" + stem, ui)
    if mesh is None:
        raise RuntimeError("SM_%s import failed" % stem)
    if nanite:
        ns = mesh.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        mesh.set_editor_property("nanite_settings", ns)
    for i in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(i, mi)
    EAL.save_loaded_asset(mesh, False)
    b = mesh.get_bounding_box()
    L.log("WEAPON SM_%s bounds min %s max %s nanite %s" % (stem, b.min, b.max, nanite))
    return mesh


sword = import_weapon("Tank_Sword", False)
shield = import_weapon("Tank_Shield", True)

# --- placement from the Tank's bones (reference pose), as for the Guard
tank = L.load_asset(TANK_MESH)
ref = unreal.AnimPoseExtensions.get_reference_pose(tank.get_editor_property("skeleton"))
W = unreal.AnimPoseSpaces.WORLD
bone = lambda n: unreal.AnimPoseExtensions.get_bone_pose(ref, n, W)
pos = lambda n: bone(n).translation
pelvis = pos("pelvis")


def hand_frame(side):
    hand = pos("hand_" + side)
    fingers = (pos("middle_01_" + side) - hand).normal()
    radial = pos("index_01_" + side) - pos("pinky_01_" + side)
    radial = (radial - fingers * radial.dot(fingers)).normal()
    palm = fingers.cross(radial).normal()
    to_body = pelvis - hand
    to_body.z = 0.0
    if palm.dot(to_body) < 0.0:  # reference pose: the palms face the body
        palm = palm * -1.0
    return hand, fingers, radial, palm


hand, fingers, radial, palm = hand_frame("r")
grip = hand + (pos("middle_01_r") - hand) * GRIP_ALONG_HAND + palm * GRIP_INTO_PALM
sword_rot = unreal.MathLibrary.make_rot_from_xz(fingers, radial * -1.0)
sword_world = unreal.Transform(grip - unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(0.0, 0.0, SWORD_GRIP_Z), sword_rot), sword_rot, unreal.Vector(1, 1, 1))
sword_rel = unreal.MathLibrary.make_relative_transform(sword_world, bone("hand_r"))

# Shield: top (+Z) on the thumb side, the forearm through the strap, the decorated face (+Y) away from the palm. A first
# version took the handle bump on -Y for the convex face and showed the straps outward (2026-11-12).
hand_l, fingers_l, radial_l, palm_l = hand_frame("l")
elbow, wrist = pos("lowerarm_l"), pos("hand_l")
strap = elbow + (wrist - elbow) * STRAP_ALONG_FOREARM
y_axis = palm_l * -1.0
z_axis = (radial_l - y_axis * radial_l.dot(y_axis)).normal()
x_axis = y_axis.cross(z_axis)
shield_rot = unreal.MathLibrary.make_rot_from_xz(x_axis, z_axis)
shield_world = unreal.Transform(strap - unreal.MathLibrary.greater_greater_vector_rotator(SHIELD_STRAP * SHIELD_SCALE, shield_rot), shield_rot,
                                unreal.Vector(SHIELD_SCALE, SHIELD_SCALE, SHIELD_SCALE))
shield_rel = unreal.MathLibrary.make_relative_transform(shield_world, bone("lowerarm_l"))
L.log("PLACE sword on hand_r %s | shield on lowerarm_l %s" % (sword_rel, shield_rel))

# --- data: a copy of the Guard's (placeholder numbers), with the bar above the horns
for src, dst in (("DA_OverheadBar_Enemy", "DA_OverheadBar_Tank"), ("DA_Enemy_Guard", "DA_Enemy_Tank")):
    if not EAL.does_asset_exist(DATA_DIR + "/" + dst):
        EAL.duplicate_asset(DATA_DIR + "/" + src, DATA_DIR + "/" + dst)
bar = L.load_asset(DATA_DIR + "/DA_OverheadBar_Tank")
bar.set_editor_property("HeightOffset", BAR_HEIGHT)
EAL.save_loaded_asset(bar, False)
definition = L.load_asset(DATA_DIR + "/DA_Enemy_Tank")
definition.set_editor_property("DisplayName", unreal.Text("Tank"))
definition.set_editor_property("OverheadBar", bar)
EAL.save_loaded_asset(definition, False)

# --- Blueprint: child of the Guard's
bp_path = BP_DIR + "/BP_DTEnemy_Tank"
if not EAL.does_asset_exist(bp_path):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", L.load_asset(GUARD_BP).generated_class())
    tools.create_asset("BP_DTEnemy_Tank", BP_DIR, unreal.Blueprint, factory)
bp = L.load_asset(bp_path)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("Definition", definition)
cdo.set_editor_property("VisualRetargeter", L.load_asset(TANK_RTG))  # before the mesh: a mesh without retargeter logs an error
cdo.set_editor_property("VisualBodyMesh", tank)
cdo.set_editor_property("HeldItems", [
    unreal.DTHeldItem(mesh=sword, bone="hand_r", offset=sword_rel),
    unreal.DTHeldItem(mesh=shield, bone="lowerarm_l", offset=shield_rel)])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BP_DTEnemy_Tank parent %s VisualBodyMesh %s HeldItems %d AttackAnimations %s" % (
    GUARD_BP, cdo.get_editor_property("VisualBodyMesh").get_name(), len(cdo.get_editor_property("HeldItems")),
    [a.animation.get_name() for a in cdo.get_editor_property("AttackAnimations")]))
L.log("DONE make_tank")
