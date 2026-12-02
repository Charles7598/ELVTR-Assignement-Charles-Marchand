"""The cast as one montage (designer, 2026-11-03: "use montage for our spell cast so I can tweak the timings", no loop).
Editor tooling only. Creates AM_Player_Cast_OneHand_Attack_01 from the whole A_Player_Cast_OneHand_Attack_01 on the
FullBody slot, with a Cast Release notify on frame 32 (the spell leaves the hand there). At runtime the wind-up (start
up to the notify) is time-scaled to the cast time; the rest plays at the montage's own speed. Assigns it to
DA_PlayerAnimSet.CastMontage and sets the Deathbolt cast time to 1.5 s (was 1.75).
Does not overwrite an existing montage (the designer tweaks it in the editor): delete it first to rebuild it.
usage: run_ue_python.ps1 -Script make_cast_montage.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

SRC = "/Game/DarkTouch/Animation/Player/A_Player_Cast_OneHand_Attack_01"
DIR, NAME = "/Game/DarkTouch/Animation/Player", "AM_Player_Cast_OneHand_Attack_01"
SET = "/Game/DarkTouch/Data/DA_PlayerAnimSet"
BOLT = "/Game/DarkTouch/Data/DA_Spell_Deathbolt"
SLOT = "FullBody"   # designer 2026-11-03 (W1-ANIM-67): cast spells play on the full body, no per-bone blend
RELEASE_FRAME, FPS = 32, 30.0
BLEND_IN, BLEND_OUT = 0.2, 0.3   # s: same feel as the old cast loop / release
DEATHBOLT_CAST = 1.5             # s (designer, 2026-11-03)
EAL = unreal.EditorAssetLibrary

seq = unreal.load_asset(SRC)
if seq is None:
    raise RuntimeError("missing " + SRC)
path = DIR + "/" + NAME
if EAL.does_asset_exist(path):
    montage = unreal.load_asset(path)
    L.log("CASTM %s exists, kept as is" % path)
else:
    factory = unreal.AnimMontageFactory()
    factory.set_editor_property("source_animation", seq)
    factory.set_editor_property("target_skeleton", seq.get_editor_property("skeleton"))
    montage = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DIR, unreal.AnimMontage, factory)
    if montage is None:
        raise RuntimeError("could not create " + path)
    for prop, t in (("blend_in", BLEND_IN), ("blend_out", BLEND_OUT)):
        b = montage.get_editor_property(prop)
        b.set_editor_property("blend_time", t)
        montage.set_editor_property(prop, b)
    unreal.AnimationLibrary.add_animation_notify_track(montage, "Cast")
    unreal.AnimationLibrary.add_animation_notify_event(montage, "Cast", RELEASE_FRAME / FPS, unreal.AnimNotify_CastRelease)
    L.log("CASTM created %s" % path)
# The slot is not a tuning choice: cast spells play on the full body (array items are copies in Python).
tracks = montage.get_editor_property("slot_anim_tracks")
track = tracks[0]
if str(track.get_editor_property("slot_name")) != SLOT:
    track.set_editor_property("slot_name", SLOT)
    tracks[0] = track
    montage.set_editor_property("slot_anim_tracks", tracks)
EAL.save_loaded_asset(montage, False)
L.log("CASTM slot %s, length %.3f, notifies %s" % (
    [str(t.get_editor_property("slot_name")) for t in montage.get_editor_property("slot_anim_tracks")], montage.get_play_length(),
    [(str(n), round(unreal.AnimationLibrary.get_anim_notify_event_trigger_time(n), 3))
     for n in unreal.AnimationLibrary.get_animation_notify_events(montage)]))

s = unreal.load_asset(SET)
s.set_editor_property("cast_montage", montage)
EAL.save_loaded_asset(s, False)
bolt = unreal.load_asset(BOLT)
L.log("CASTM Deathbolt cast %.2f -> %.2f" % (bolt.get_editor_property("cast_time"), DEATHBOLT_CAST))
bolt.set_editor_property("cast_time", DEATHBOLT_CAST)
EAL.save_loaded_asset(bolt, False)
L.log("CASTM done: anim set montage %s" % s.get_editor_property("cast_montage").get_name())
