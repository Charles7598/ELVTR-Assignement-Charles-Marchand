"""Shared helpers for setting up an enemy type from its AccuRIG body, Meshy weapons and Mixamo clips (editor tooling).
Used by make_blademaster.py (make_guard_weapons.py and make_tank.py keep their own copies, they came first)."""
import os
import unreal
import dt_anim_lib as L

ROOT = "E:/GitHub/BB/DarkTouch"
CONVERTED = ROOT + "/UE5 Project/SourceArt/Animation/Mixamo/Converted"
WEAPON_DIR = "/Game/DarkTouch/Weapons"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
OPTS = unreal.AnimPoseEvaluationOptions()
W = unreal.AnimPoseSpaces.WORLD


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
    """Art/Weapons/SM_<stem>.fbx (metres) with T_<stem>_<BaseColor|Metallic|Normal|Roughness>.(png|jpg) -> SM_/MI_/T_."""
    L.use_legacy_fbx()
    L.ensure_dir(WEAPON_DIR)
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
    ui.static_mesh_import_data.set_editor_property("import_uniform_scale", 100.0)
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
    L.log("WEAPON SM_%s bounds min %s max %s" % (stem, b.min, b.max))
    return mesh


class RefPose:
    """A body's reference pose: bone transforms in component space and the frame of each hand."""

    def __init__(self, mesh):
        self.pose = unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property("skeleton"))

    def bone(self, n):
        return unreal.AnimPoseExtensions.get_bone_pose(self.pose, n, W)

    def pos(self, n):
        return self.bone(n).translation

    def hand_frame(self, side):
        """Finger direction, thumb-side direction and palm normal (the palms face the body in the reference pose)."""
        hand = self.pos("hand_" + side)
        fingers = (self.pos("middle_01_" + side) - hand).normal()
        radial = self.pos("index_01_" + side) - self.pos("pinky_01_" + side)
        radial = (radial - fingers * radial.dot(fingers)).normal()
        palm = fingers.cross(radial).normal()
        to_body = self.pos("pelvis") - hand
        to_body.z = 0.0
        if palm.dot(to_body) < 0.0:
            palm = palm * -1.0
        return hand, fingers, radial, palm


def bone_at(anim, t, b):
    return unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, OPTS), b, W).translation


def import_clip(fbx_name, anim_dir, name, root_motion=False):
    """A Mixamo clip onto SK_Mannequin. root_motion=False: root locked (plays in place); True: its movement drives the
    character (root motion on, root not locked)."""
    L.use_legacy_fbx()
    L.ensure_dir(anim_dir)
    L.import_fbx_animation(CONVERTED + "/" + fbx_name, anim_dir, name, L.MANNY_SKELETON)
    anim = L.load_asset(anim_dir + "/" + name)
    anim.set_editor_property("enable_root_motion", root_motion)
    anim.set_editor_property("force_root_lock", not root_motion)
    EAL.save_loaded_asset(anim, False)
    L.log("CLIP %s length %.2f s root motion %s" % (name, anim.get_play_length(), root_motion))
    return anim


def fastest_hand_time(anim, bone="hand_r", fps=60):
    """When the hand moves fastest (the blade's swing): the clip's hit moment."""
    length = anim.get_play_length()
    steps = max(2, int(length * fps))
    prev, best, best_t = None, -1.0, 0.0
    for s in range(steps + 1):
        t = length * s / steps
        p = bone_at(anim, t, bone)
        if prev is not None:
            speed = (p - prev).length() * steps / length
            if speed > best:
                best, best_t = speed, t
        prev = p
    return best_t, best


def in_place_run_speed(run):
    """Speed an in-place run was authored at: the planted foot's sliding speed (median), cm/s."""
    length = run.get_play_length()
    p0, p1 = bone_at(run, 0.0, "root"), bone_at(run, length, "root")
    native = ((p1.x - p0.x) ** 2 + (p1.y - p0.y) ** 2) ** 0.5 / length
    if native >= 50.0:
        return native
    steps = max(2, int(length * 120))
    feet = {b: [bone_at(run, length * s / steps, b) for s in range(steps + 1)] for b in ("ball_l", "ball_r")}
    floor = min(p.z for b in feet for p in feet[b])
    dt = length / steps
    speeds = []
    for s in range(steps):
        low = min(feet, key=lambda b: feet[b][s].z)
        a, b2 = feet[low][s], feet[low][s + 1]
        if a.z <= floor + 3.0 and b2.z <= floor + 3.0:
            speeds.append(((b2.x - a.x) ** 2 + (b2.y - a.y) ** 2) ** 0.5 / dt)
    if len(speeds) < 4:
        raise RuntimeError("%s: no planted-foot frames found" % run.get_name())
    speeds.sort()
    return speeds[len(speeds) // 2]


def make_anim_set(src_set, dst_set, idle, run):
    """A copy of src_set with this idle, and this run forward and on the two front diagonals."""
    if not EAL.does_asset_exist(dst_set):
        EAL.duplicate_asset(src_set, dst_set)
    ds = L.load_asset(dst_set)
    c = unreal.CharacterAnimClip()
    c.set_editor_property("sequence", idle)
    c.set_editor_property("blend_in_time", 0.2)
    ds.set_editor_property("idle", c)
    native = in_place_run_speed(run)
    dirs = []
    for d in ds.get_editor_property("run_directions"):
        angle = d.get_editor_property("angle")
        if abs(angle) <= 45.0:
            nd = unreal.CharacterRunDirection()
            nd.set_editor_property("angle", angle)
            nd.set_editor_property("sequence", run)
            nd.set_editor_property("native_speed", round(native))
            nd.set_editor_property("body_yaw_offset", angle)
            d = nd
        dirs.append(d)
    ds.set_editor_property("run_directions", dirs)
    EAL.save_loaded_asset(ds, False)
    L.log("SET %s idle %s run %s at %.0f cm/s" % (ds.get_name(), idle.get_name(), run.get_name(), native))
    return ds


def make_anim_blueprint(abp_dir, abp_name, anim_set):
    """Thin ABP: parent ULayeredCharacterAnimInstance, AnimSet = anim_set. Returns its generated class."""
    abp_path = abp_dir + "/" + abp_name
    abp = L.load_asset(abp_path) if EAL.does_asset_exist(abp_path) else None
    if abp is None:
        f = unreal.AnimBlueprintFactory()
        f.set_editor_property("target_skeleton", L.load_asset(L.MANNY_SKELETON))
        f.set_editor_property("parent_class", unreal.LayeredCharacterAnimInstance)
        f.set_editor_property("preview_skeletal_mesh", L.load_asset(L.MANNY_MESH))
        abp = tools.create_asset(abp_name, abp_dir, unreal.AnimBlueprint, f)
    unreal.BlueprintEditorLibrary.compile_blueprint(abp)
    abp_class = unreal.load_object(None, abp_path + "." + abp_name + "_C")
    unreal.get_default_object(abp_class).set_editor_property("anim_set", anim_set)
    unreal.BlueprintEditorLibrary.compile_blueprint(abp)
    EAL.save_loaded_asset(abp, False)
    return abp_class
