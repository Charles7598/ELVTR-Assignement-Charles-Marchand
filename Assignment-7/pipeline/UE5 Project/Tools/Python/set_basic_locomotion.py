"""Basic locomotion for the player (designer, 2026-11-02: "on dégage les animations de locomotion pour l'instant, on
garde celle de base, pas besoin de les supprimer"): DA_PlayerAnimSet's locomotion entries point at the UE5 template
clips (/Game/Characters/Mannequins/Anims/Unarmed). The GASP A_Player_* clips stay in the project, unused.
  - idle: not touched (A_Player_Idle_Standing since 2026-11-03, see import_player_idle.py); 8 run directions MF_Unarmed_Jog_* (600 cm/s, measured with verify_anims.py), no body yaw offset
  - jump MM_Jump, fall MM_Fall_Loop, land MM_Land standing only (no root motion, played from 0); no running land: the
    template has none and MM_Land stopped the run after a jump (designer 2026-11-03), so a landing while moving goes
    straight back to the run loop
  - turn in place off, no turn-around clip (the turn clips stay assigned, unused)
  - casts, hit reacts and stun are not touched
Prints the previous values first (to restore them).
usage: run_ue_python.ps1 -Script set_basic_locomotion.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

SET = "/Game/DarkTouch/Data/DA_PlayerAnimSet"
A = "/Game/Characters/Mannequins/Anims/Unarmed/"
JOG_SPEED = 600.0
# Only the impact of MM_Land: past 0.25 s it stands up to the template idle height (pelvis 94 cm) instead of going to
# A_Player_Idle_Standing (pelvis ~82 cm, reached at 0.25 s). Designer 2026-11-03: "passer sur le nouvel idle bien plus rapidement".
LAND_MAX = 0.25
RUNS = [(0.0, "Jog/MF_Unarmed_Jog_Fwd"), (45.0, "Jog/MF_Unarmed_Jog_Fwd_Right"), (-45.0, "Jog/MF_Unarmed_Jog_Fwd_Left"),
        (90.0, "Jog/MF_Unarmed_Jog_Right"), (-90.0, "Jog/MF_Unarmed_Jog_Left"), (135.0, "Jog/MF_Unarmed_Jog_Bwd_Right"),
        (-135.0, "Jog/MF_Unarmed_Jog_Bwd_Left"), (180.0, "Jog/MF_Unarmed_Jog_Bwd")]

s = unreal.load_asset(SET)
name = lambda o: o.get_name() if o else None


def describe(clip):
    return "%s rate %.2f start %.2f max %.2f blend %.2f" % (
        name(clip.get_editor_property("sequence")), clip.get_editor_property("play_rate"),
        clip.get_editor_property("start_time"), clip.get_editor_property("max_duration"),
        clip.get_editor_property("blend_in_time"))


for p in ("idle", "jump_start_stand", "jump_start_run", "fall_loop", "land_stand", "land_run", "turn_around_clip"):
    L.log("BEFORE %s: %s" % (p, describe(s.get_editor_property(p))))
for r in s.get_editor_property("run_directions"):
    L.log("BEFORE run %.0f: %s native %.0f yaw %.0f" % (r.get_editor_property("angle"), name(r.get_editor_property("sequence")),
                                                      r.get_editor_property("native_speed"), r.get_editor_property("body_yaw_offset")))
L.log("BEFORE turn in place %s" % s.get_editor_property("enable_turn_in_place"))


def clip(prop, path, max_duration=0.0):
    c = s.get_editor_property(prop)
    seq = unreal.load_asset(A + path) if path else None
    if path and seq is None:
        raise RuntimeError("missing " + A + path)
    c.set_editor_property("sequence", seq)
    c.set_editor_property("play_rate", 1.0)
    c.set_editor_property("start_time", 0.0)
    c.set_editor_property("max_duration", max_duration)
    s.set_editor_property(prop, c)


# idle: A_Player_Idle_Standing, set by import_player_idle.py (designer 2026-11-03), not touched here
clip("jump_start_stand", "Jump/MM_Jump")
clip("jump_start_run", "Jump/MM_Jump")
clip("fall_loop", "Jump/MM_Fall_Loop")
clip("land_stand", "Jump/MM_Land", LAND_MAX)
clip("land_run", None)
clip("turn_around_clip", None)
runs = []
for angle, path in RUNS:
    seq = unreal.load_asset(A + path)
    if seq is None:
        raise RuntimeError("missing " + A + path)
    r = unreal.CharacterRunDirection()
    r.set_editor_property("angle", angle)
    r.set_editor_property("sequence", seq)
    r.set_editor_property("native_speed", JOG_SPEED)
    r.set_editor_property("body_yaw_offset", 0.0)
    runs.append(r)
s.set_editor_property("run_directions", runs)
s.set_editor_property("enable_turn_in_place", False)
unreal.EditorAssetLibrary.save_loaded_asset(s, False)
for p in ("idle", "jump_start_stand", "jump_start_run", "fall_loop", "land_stand", "land_run", "turn_around_clip"):
    L.log("AFTER %s: %s" % (p, describe(s.get_editor_property(p))))
L.log("AFTER runs %s, turn in place %s" % ([(r.get_editor_property("angle"), name(r.get_editor_property("sequence")))
                                           for r in s.get_editor_property("run_directions")], s.get_editor_property("enable_turn_in_place")))
