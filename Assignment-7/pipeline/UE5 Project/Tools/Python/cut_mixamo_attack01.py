"""Splits the Mixamo 1H Magic Attack 01 into the Deathbolt cast pair (designer, 2026-10-28). Editor tooling only.
  Loop_Attack01   : wind-up held while casting, a ping-pong of frames 0.30-0.50 s (seamless loop)
  Release_Attack01: the throw and the return to rest, 0.55-1.90 s
Ranges from analyze_motion.py: hand_r is pulled back at ~0.47 s, thrust peaks at 0.80 s (825 cm/s), arm
extended 1.0-1.3 s, back at rest ~1.9 s.
usage: run_ue_python.ps1 -Script cut_mixamo_attack01.py"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

FPS = 30.0
SRC = "/Game/DarkTouch/Animation/Player/A_Player_Cast_OneHand_Attack_01"
DST = "/Game/DarkTouch/Animation/Player/A_Player_Cast_OneHand_"


def build_from_frames(src_path, dst_path, frames):
    """Duplicate src into dst made of the given source frames, in order (one key per listed frame)."""
    dst_dir, dst_name = dst_path.rsplit("/", 1)
    if unreal.EditorAssetLibrary.does_asset_exist(dst_path):
        unreal.EditorAssetLibrary.delete_asset(dst_path)
    src = L.load_asset(src_path)
    dup = unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset(dst_name, dst_dir, src)
    lib = unreal.AnimationLibrary
    keys = {}
    for bone in lib.get_animation_track_names(dup):
        trs = [lib.get_bone_pose_for_frame(src, bone, f, False) for f in frames]
        keys[str(bone)] = ([t.translation for t in trs], [t.rotation for t in trs], [t.scale3d for t in trs])
    n = len(frames) - 1
    ctrl = dup.controller
    ctrl.open_bracket("frames", False)
    ctrl.resize_in_frames(unreal.FrameNumber(n), unreal.FrameNumber(n), unreal.FrameNumber(int(round(src.get_play_length() * FPS))), False)
    for bone, (pos, rot, sc) in keys.items():
        ctrl.set_bone_track_keys(bone, pos, rot, sc, False)
    ctrl.close_bracket(False)
    unreal.EditorAssetLibrary.save_loaded_asset(dup)
    return dup


a, b = 9, 15   # 0.30 s .. 0.50 s
loop = build_from_frames(SRC, DST + "Loop_Attack01", list(range(a, b + 1)) + list(range(b - 1, a - 1, -1)))
L.log("LOOP Loop_Attack01 len=%.3f" % loop.get_play_length())
rel = L.cut_animation(SRC, DST + "Release_Attack01", 0.55, 1.90)
L.log("CUT Release_Attack01 len=%.3f" % rel.get_play_length())
