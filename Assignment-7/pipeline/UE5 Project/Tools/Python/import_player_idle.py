"""The player idle becomes the Mixamo "Standing Idle" (designer, 2026-11-03). Editor tooling only.
Imports SourceArt/Animation/Mixamo/Converted/StandingIdle.UE.fbx (Mixamo Converter: already on the Manny skeleton) as
/Game/DarkTouch/Animation/Player/A_Player_Idle_Standing, logs how far the root and feet drift over the loop (the root
is locked in game), and sets it as DA_PlayerAnimSet.Idle (rate 1, from 0). Prints the previous idle first (to restore).
usage: run_ue_python.ps1 -Script import_player_idle.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

FBX = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted/StandingIdle.UE.fbx"
DIR, NAME = "/Game/DarkTouch/Animation/Player", "A_Player_Idle_Standing"
SET = "/Game/DarkTouch/Data/DA_PlayerAnimSet"
EAL = unreal.EditorAssetLibrary
P = unreal.AnimPoseExtensions

L.use_legacy_fbx()
if EAL.does_asset_exist(DIR + "/" + NAME):
    EAL.delete_asset(DIR + "/" + NAME)
L.import_fbx_animation(FBX, DIR, NAME, L.MANNY_SKELETON)
seq = unreal.load_asset(DIR + "/" + NAME)
if seq is None:
    raise RuntimeError("import failed: " + FBX)
seq.set_editor_property("enable_root_motion", False)


def bake_root_into_children(anim):
    """The converter puts the hip sway on the root, which the game locks (the feet would slide): keep the root at its
    first-frame pose and give its motion to its direct children instead (same world pose for every bone)."""
    lib = unreal.AnimationLibrary
    tracks = {str(t) for t in lib.get_animation_track_names(anim)}
    children = [b for b in ("pelvis", "ik_foot_root", "ik_hand_root", "interaction", "center_of_mass") if b in tracks]
    keys = lib.get_num_frames(anim) + 1
    roots = [lib.get_bone_pose_for_frame(anim, "root", f, False) for f in range(keys)]
    root0_inv = roots[0].inverse()
    baked = {}
    for bone in children:
        locs = [lib.get_bone_pose_for_frame(anim, bone, f, False) for f in range(keys)]
        # child world = local * root_f; keep it with root_0: local' = local * root_f * root_0^-1
        new = [locs[f] * roots[f] * root0_inv for f in range(keys)]
        baked[bone] = new
    ctrl = anim.controller
    ctrl.open_bracket("bake root into children", False)
    ctrl.set_bone_track_keys("root", [roots[0].translation] * keys, [roots[0].rotation] * keys, [roots[0].scale3d] * keys, False)
    for bone, trs in baked.items():
        ctrl.set_bone_track_keys(bone, [t.translation for t in trs], [t.rotation for t in trs], [t.scale3d for t in trs], False)
    ctrl.close_bracket(False)
    L.log("IDLE baked the root motion into %s (%d keys)" % (children, keys))


bake_root_into_children(seq)
EAL.save_loaded_asset(seq, False)


def drift(bone):
    o = unreal.AnimPoseEvaluationOptions()
    o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    o.set_editor_property("extract_root_motion", False)
    n, ln = unreal.AnimationLibrary.get_num_frames(seq), seq.get_play_length()
    pts = [P.get_bone_pose(P.get_anim_pose_at_time(seq, min(ln, ln * i / max(1, n)), o), bone, unreal.AnimPoseSpaces.WORLD).translation
           for i in range(n + 1)]
    xy = max(((p.x - pts[0].x) ** 2 + (p.y - pts[0].y) ** 2) ** .5 for p in pts)
    loop = ((pts[-1].x - pts[0].x) ** 2 + (pts[-1].y - pts[0].y) ** 2 + (pts[-1].z - pts[0].z) ** 2) ** .5
    return xy, loop


L.log("IDLE %s: length %.2f s, %d frames, skeleton %s" % (NAME, seq.get_play_length(), unreal.AnimationLibrary.get_num_frames(seq),
                                                         seq.get_editor_property("skeleton").get_name()))
for bone in ("root", "pelvis", "foot_l", "foot_r"):
    xy, loop = drift(bone)
    L.log("IDLE %s: max XY drift %.1f cm, end vs start %.1f cm" % (bone, xy, loop))

s = unreal.load_asset(SET)
idle = s.get_editor_property("idle")
old = idle.get_editor_property("sequence")
L.log("IDLE previous: %s rate %.2f start %.2f" % (old.get_path_name() if old else None, idle.get_editor_property("play_rate"),
                                                 idle.get_editor_property("start_time")))
idle.set_editor_property("sequence", seq)
idle.set_editor_property("play_rate", 1.0)
idle.set_editor_property("start_time", 0.0)
s.set_editor_property("idle", idle)
EAL.save_loaded_asset(s, False)
L.log("IDLE DA_PlayerAnimSet.Idle = %s" % s.get_editor_property("idle").get_editor_property("sequence").get_name())
