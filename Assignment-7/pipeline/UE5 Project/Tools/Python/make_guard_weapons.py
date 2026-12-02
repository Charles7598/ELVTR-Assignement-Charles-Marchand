"""Guard armed (designer, 2026-11-11): sword in the right hand, shield on the left forearm, two Mixamo sword-and-shield
slashes as its attack. Editor tooling only. Re-runnable.
  - imports SourceArt/Animation/Mixamo/Converted/SwordAndShieldSlash_01/02.UE.fbx onto SK_Mannequin as
    /Game/DarkTouch/Animation/Enemy/Guard/A_Guard_Slash_01/02 (root locked: the Guard swings in place)
  - HitTime of each slash = the moment the right hand moves fastest (the blade's swing)
  - imports Art/Weapons/SM_Guard_Sword / SM_Guard_Shield (Nanite on the shield) with MI_Guard_Sword / MI_Guard_Shield
    (M_Character)
  - places them from the Guard's bones (SKM_Guard_AR reference pose): the sword's grip in the right palm, blade out of
    the thumb side; the shield's strap on the left forearm, boss facing out
  - BP_DTEnemy_Guard: HeldItems and AttackAnimations
usage: run_ue_python.ps1 -Script make_guard_weapons.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

ROOT = "E:/GitHub/BB/DarkTouch"
CONVERTED = ROOT + "/UE5 Project/SourceArt/Animation/Mixamo/Converted"
ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Guard"
WEAPON_DIR = "/Game/DarkTouch/Weapons"
GUARD_MESH = "/Game/DarkTouch/Characters/Guard/SKM_Guard_AR"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard"
SHIELD_SCALE = 0.8          # the Meshy shield is 1 m across: 80 cm
SWORD_GRIP_Z = 87.5         # cm: middle of the grip (crossguard top at 80, pommel from 95), the blade is below
SHIELD_STRAP = unreal.Vector(0.0, -10.0, 50.0)  # cm, shield space: the boss is on +Y (front), the strap behind it on -Y
GRIP_ALONG_HAND = 0.75      # from the wrist (0) to the middle knuckle (1)
GRIP_INTO_PALM = 3.5        # cm toward the palm
STRAP_ALONG_FOREARM = 0.6   # from the elbow (0) to the wrist (1)
STRAP_OUT = 0.0             # cm: the forearm passes through the strap
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.use_legacy_fbx()

# --- attacks
attacks = []
for i in (1, 2):
    name = "A_Guard_Slash_%02d" % i
    L.import_fbx_animation(CONVERTED + "/SwordAndShieldSlash_%02d.UE.fbx" % i, ANIM_DIR, name, L.MANNY_SKELETON)
    anim = L.load_asset(ANIM_DIR + "/" + name)
    anim.set_editor_property("enable_root_motion", False)
    anim.set_editor_property("force_root_lock", True)
    EAL.save_loaded_asset(anim, False)
    length = anim.get_play_length()
    opts = unreal.AnimPoseEvaluationOptions()
    steps = max(2, int(length * 60))
    prev, best, best_t = None, -1.0, 0.0
    first = last = None
    for s in range(steps + 1):
        t = length * s / steps
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)
        p = unreal.AnimPoseExtensions.get_bone_pose(pose, "hand_r", unreal.AnimPoseSpaces.WORLD).translation
        pel = unreal.AnimPoseExtensions.get_bone_pose(pose, "pelvis", unreal.AnimPoseSpaces.WORLD).translation
        if first is None:
            first = pel
        last = pel
        if prev is not None:
            speed = (p - prev).length() * steps / length
            if speed > best:
                best, best_t = speed, t
        prev = p
    L.log("ATTACK %s length %.2f s, hand fastest at %.2f s (%.0f cm/s), pelvis moves %s" % (name, length, best_t, best, last - first))
    attacks.append(unreal.DTEnemyAttackAnimation(animation=anim, hit_time=round(best_t, 2)))

# --- weapons
L.ensure_dir(WEAPON_DIR)


def import_texture(path, name, kind):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", WEAPON_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    tools.import_asset_tasks([task])
    t = unreal.load_asset(WEAPON_DIR + "/" + name)
    t.set_editor_property("srgb", kind == "BaseColor")
    if kind == "Normal":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif kind != "BaseColor":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_loaded_asset(t, False)
    return t


def import_weapon(stem, nanite):
    mi_path = WEAPON_DIR + "/MI_" + stem
    if not EAL.does_asset_exist(mi_path):
        mi = tools.create_asset("MI_" + stem, WEAPON_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", unreal.load_asset("/Game/DarkTouch/Characters/M_Character"))
    mi = unreal.load_asset(mi_path)
    for kind in ("BaseColor", "Metallic", "Normal", "Roughness"):
        t = import_texture("%s/Art/Weapons/T_%s_%s.png" % (ROOT, stem, kind), "T_%s_%s" % (stem, kind), kind)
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
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", "%s/Art/Weapons/SM_%s.fbx" % (ROOT, stem))
    task.set_editor_property("destination_path", WEAPON_DIR)
    task.set_editor_property("destination_name", "SM_" + stem)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", ui)
    tools.import_asset_tasks([task])
    mesh = unreal.load_asset(WEAPON_DIR + "/SM_" + stem)
    if mesh is None:
        raise RuntimeError("SM_%s import failed" % stem)
    if nanite:
        parent = unreal.load_asset("/Game/DarkTouch/Characters/M_Character")
        if not parent.get_editor_property("used_with_nanite"):  # else the Nanite mesh renders the default material
            parent.set_editor_property("used_with_nanite", True)
            EAL.save_loaded_asset(parent, False)
        ns = mesh.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        mesh.set_editor_property("nanite_settings", ns)
    for i in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(i, mi)
    EAL.save_loaded_asset(mesh, False)
    b = mesh.get_bounding_box()
    L.log("WEAPON SM_%s bounds min %s max %s nanite %s" % (stem, b.min, b.max, nanite))
    return mesh


sword = import_weapon("Guard_Sword", False)
shield = import_weapon("Guard_Shield", True)

# --- placement from the Guard's bones (reference pose)
guard = unreal.load_asset(GUARD_MESH)
ref = unreal.AnimPoseExtensions.get_reference_pose(guard.get_editor_property("skeleton"))
W = unreal.AnimPoseSpaces.WORLD


def bone(n):
    return unreal.AnimPoseExtensions.get_bone_pose(ref, n, W)


def pos(n):
    return bone(n).translation


pelvis = pos("pelvis")


def hand_frame(side):
    """Finger direction, thumb-side direction and palm normal of a hand, from joint positions."""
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


# Sword: blade out of the thumb side, so the pommel (+Z) points to the pinky side; the edges along the fingers (X).
hand, fingers, radial, palm = hand_frame("r")
grip = hand + (pos("middle_01_r") - hand) * GRIP_ALONG_HAND + palm * GRIP_INTO_PALM
sword_rot = unreal.MathLibrary.make_rot_from_xz(fingers, radial * -1.0)
sword_world = unreal.Transform(grip - unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(0.0, 0.0, SWORD_GRIP_Z), sword_rot), sword_rot, unreal.Vector(1, 1, 1))
sword_rel = unreal.MathLibrary.make_relative_transform(sword_world, bone("hand_r"))

# Shield: top (+Z) on the thumb side, the forearm through the strap, the boss (+Y, front) away from the palm. The first
# version had the boss toward the palm, the designer saw the shield turned the wrong way (2026-11-11).
hand_l, fingers_l, radial_l, palm_l = hand_frame("l")
elbow, wrist = pos("lowerarm_l"), pos("hand_l")
strap = elbow + (wrist - elbow) * STRAP_ALONG_FOREARM + palm_l * STRAP_OUT
y_axis = palm_l * -1.0
z_axis = (radial_l - y_axis * radial_l.dot(y_axis)).normal()
x_axis = y_axis.cross(z_axis)
shield_rot = unreal.MathLibrary.make_rot_from_xz(x_axis, z_axis)
shield_world = unreal.Transform(strap - unreal.MathLibrary.greater_greater_vector_rotator(SHIELD_STRAP * SHIELD_SCALE, shield_rot), shield_rot,
                                unreal.Vector(SHIELD_SCALE, SHIELD_SCALE, SHIELD_SCALE))
shield_rel = unreal.MathLibrary.make_relative_transform(shield_world, bone("lowerarm_l"))
L.log("PLACE sword on hand_r %s | shield on lowerarm_l %s" % (sword_rel, shield_rel))

# --- Blueprint
bp = unreal.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("HeldItems", [
    unreal.DTHeldItem(mesh=sword, bone="hand_r", offset=sword_rel),
    unreal.DTHeldItem(mesh=shield, bone="lowerarm_l", offset=shield_rel)])
cdo.set_editor_property("AttackAnimations", attacks)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BP HeldItems %d AttackAnimations %s" % (len(cdo.get_editor_property("HeldItems")),
      [(a.animation.get_name(), a.hit_time) for a in cdo.get_editor_property("AttackAnimations")]))
L.log("DONE make_guard_weapons")
