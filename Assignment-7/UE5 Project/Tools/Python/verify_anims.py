"""Report skeleton, length, root-motion drift of every AnimSequence in a folder. usage: verify_anims.py <folder> [<folder>...]
drift = displacement of the 'root' bone (and pelvis) between first and last frame, in cm, with horizontal speed cm/s."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
def pos(anim, bone, t):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    opts.set_editor_property("extract_root_motion", False)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)
    return unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD).translation
for folder in sys.argv[1:]:
    for ad in sorted(ar.get_assets_by_path(folder, recursive=True), key=lambda a: str(a.asset_name)):
        if str(ad.asset_class_path.asset_name) != "AnimSequence": continue
        a = ad.get_asset()
        ln = a.get_play_length()
        sk = a.get_skeleton().get_path_name() if a.get_skeleton() else None
        out = []
        for b in ("root", "pelvis"):
            try:
                p0, p1 = pos(a, b, 0.0), pos(a, b, max(ln - 1e-3, 0))
                dx, dy, dz = p1.x - p0.x, p1.y - p0.y, p1.z - p0.z
                out.append("%s d=(%.0f,%.0f,%.0f) hspeed=%.0f" % (b, dx, dy, dz, ((dx*dx+dy*dy) ** .5) / ln))
            except Exception as e:
                out.append("%s ERR %s" % (b, e))
        notifies = len(unreal.AnimationLibrary.get_animation_notify_events(a)) if hasattr(unreal.AnimationLibrary, "get_animation_notify_events") else -1
        rm = a.get_editor_property("enable_root_motion")
        L.log("ANIM %s len=%.3f frames=%d rootmotion=%s notifies=%d skel=%s | %s" % (str(ad.asset_name), ln, unreal.AnimationLibrary.get_num_frames(a), rm, notifies, sk.split('.')[0], " | ".join(out)))
