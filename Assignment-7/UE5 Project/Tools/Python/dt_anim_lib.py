"""Shared helpers for animation import/retarget scripts (editor tooling only, no gameplay logic)."""
import os
import unreal

MANNY_SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MANNY_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"


def log(msg):
    unreal.log("PY_ " + msg)


def load_asset(path):
    a = unreal.EditorAssetLibrary.load_asset(path)
    if a is None:
        log("ERROR cannot load " + path)
    return a


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def use_legacy_fbx():
    """Interchange refuses FBX whose length is not frame aligned; the legacy importer snaps it."""
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")


def import_fbx_animation(fbx_file, dest_dir, dest_name, skeleton_path=None, uniform_scale=1.0):
    """Import the animation of an FBX (no mesh). skeleton_path None = FBX creates its own skeleton (needs mesh)."""
    ensure_dir(dest_dir)
    ui = unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_as_skeletal", True)
    if skeleton_path:
        ui.set_editor_property("skeleton", load_asset(skeleton_path))
    d = ui.anim_sequence_import_data
    d.set_editor_property("import_uniform_scale", uniform_scale)
    d.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    d.set_editor_property("use_default_sample_rate", True)
    d.set_editor_property("snap_to_closest_frame_boundary", True)
    d.set_editor_property("import_custom_attribute", True)
    task = unreal.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("filename", fbx_file)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", dest_name)
    task.set_editor_property("options", ui)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.get_editor_property("imported_object_paths")]


def anim_info(path):
    a = load_asset(path)
    if a is None:
        return None
    n = a.get_editor_property("number_of_sampled_keys") if hasattr(a, "number_of_sampled_keys") else -1
    try:
        n = unreal.AnimationLibrary.get_num_frames(a)
    except Exception:
        pass
    return dict(path=path, length=a.get_editor_property("sequence_length") if False else a.get_play_length(),
                frames=n, rate=unreal.AnimationLibrary.get_frame_rate(a) if hasattr(unreal.AnimationLibrary, "get_frame_rate") else None,
                skeleton=a.get_skeleton().get_path_name() if a.get_skeleton() else None)


def get_controller(anim):
    for attr in ("controller",):
        try:
            return anim.get_editor_property(attr)
        except Exception:
            pass
    return unreal.AnimationLibrary and anim.controller


def cut_animation(src_path, dst_path, start_sec, end_sec, fps=30.0):
    """Duplicate src into dst and keep only [start_sec, end_sec] (frame aligned). Returns the new asset."""
    dst_dir, dst_name = dst_path.rsplit("/", 1)
    ensure_dir(dst_dir)
    if unreal.EditorAssetLibrary.does_asset_exist(dst_path):
        unreal.EditorAssetLibrary.delete_asset(dst_path)
    src = load_asset(src_path)
    dup = unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset(dst_name, dst_dir, src)
    ctrl = dup.controller
    lib = unreal.AnimationLibrary
    fa = int(round(start_sec * fps))
    fb = int(round(end_sec * fps))
    n = fb - fa
    # read the kept slice of every bone track first, then truncate the sequence and write the slice back
    slices = {}
    for bone in lib.get_animation_track_names(dup):
        trs = [lib.get_bone_pose_for_frame(src, bone, f, False) for f in range(fa, fb + 1)]
        slices[str(bone)] = ([t.translation for t in trs], [t.rotation for t in trs], [t.scale3d for t in trs])
    ctrl.open_bracket("cut", False)
    ctrl.resize_in_frames(unreal.FrameNumber(n), unreal.FrameNumber(n), unreal.FrameNumber(int(round(src.get_play_length() * fps))), False)
    for bone, (pos, rot, sc) in slices.items():
        ctrl.set_bone_track_keys(bone, pos, rot, sc, False)
    ctrl.close_bracket(False)
    unreal.EditorAssetLibrary.save_loaded_asset(dup)
    return dup


def import_fbx_with_skeleton(fbx_file, dest_dir, dest_name, uniform_scale=1.0):
    """Import an FBX (skeleton only or skinned) creating its own skeleton/mesh + the animation."""
    ensure_dir(dest_dir)
    ui = unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_as_skeletal", True)
    ui.skeletal_mesh_import_data.set_editor_property("import_uniform_scale", uniform_scale)
    ui.anim_sequence_import_data.set_editor_property("import_uniform_scale", uniform_scale)
    ui.anim_sequence_import_data.set_editor_property("snap_to_closest_frame_boundary", True)
    task = unreal.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("filename", fbx_file)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", dest_name)
    task.set_editor_property("options", ui)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.get_editor_property("imported_object_paths")]


def lock_bone_horizontal(anim, bone, fps=30.0):
    """Remove horizontal drift of a bone (component space X/Y of its local translation relative to frame 0).
    Used to make a Mixamo clip strictly in place (hit reacts must never move the character)."""
    lib = unreal.AnimationLibrary
    n = unreal.AnimationLibrary.get_num_frames(anim)
    trs = [lib.get_bone_pose_for_frame(anim, bone, f, False) for f in range(n)]
    p0 = trs[0].translation
    pos = [unreal.Vector(p0.x, p0.y, t.translation.z) for t in trs]  # keep vertical motion
    rot = [t.rotation for t in trs]
    sc = [t.scale3d for t in trs]
    ctrl = anim.controller
    ctrl.open_bracket("lock horizontal", False)
    ctrl.set_bone_track_keys(bone, pos, rot, sc, False)
    ctrl.close_bracket(False)
    unreal.EditorAssetLibrary.save_loaded_asset(anim)


RETARGET_DIR = "/Game/DarkTouch/Animation/Retargeting"
MANNY_RIG = RETARGET_DIR + "/IK_Manny_Retarget"


def make_retargeter(mesh_path, suffix):
    """IK Rig (auto-generated chains) for a source mesh + IK Retargeter source -> DarkTouch Manny. Returns the retargeter."""
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    def make(name, cls, factory):
        p = RETARGET_DIR + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(p):
            unreal.EditorAssetLibrary.delete_asset(p)
        return tools.create_asset(name, RETARGET_DIR, cls, factory)
    mesh = load_asset(mesh_path)
    rig = make("IK_" + suffix, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    rc = unreal.IKRigController.get_controller(rig)
    rc.set_skeletal_mesh(mesh)
    log("AUTO chains ok=%s" % rc.apply_auto_generated_retarget_definition())
    unreal.EditorAssetLibrary.save_loaded_asset(rig)
    rtg = make("RTG_%s_to_Manny" % suffix, unreal.IKRetargeter, unreal.IKRetargetFactory())
    ctl = unreal.IKRetargeterController.get_controller(rtg)
    ctl.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, rig)
    ctl.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, load_asset(MANNY_RIG))
    ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, mesh)
    ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, load_asset(MANNY_MESH))
    unreal.EditorAssetLibrary.save_loaded_asset(rtg)
    return rtg
