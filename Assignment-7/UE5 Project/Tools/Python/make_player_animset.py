"""Creates (or updates) the player's animation data and thin anim Blueprint. Editor tooling only: every rule is in C++
(ULayeredCharacterAnimInstance, GameSystems/CharacterAnimation); this script only fills the data asset.
  - /Game/DarkTouch/Data/DA_PlayerAnimSet (UCharacterAnimSet): which clip per state, native speeds, blends, thresholds
  - /Game/DarkTouch/Blueprints/ABP_DTPlayer (anim Blueprint, parent ULayeredCharacterAnimInstance, AnimSet = DA)
  - BP_DTPlayerCharacter.BodyAnimClass = ABP_DTPlayer
Values marked PLACEHOLDER are first-version feel values for the designer to tune in the editor.
usage: run_ue_python.ps1 -Script make_player_animset.py"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal

ANIM = "/Game/DarkTouch/Animation/Player/"
LOCO = ANIM + "Locomotion/"
DA_DIR, DA_NAME = "/Game/DarkTouch/Data", "DA_PlayerAnimSet"
ABP_DIR, ABP_NAME = "/Game/DarkTouch/Blueprints", "ABP_DTPlayer"
PLAYER_BP = "/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
PREVIEW_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"

def log(msg):
    unreal.log("PY_ " + msg)

def seq(path):
    a = unreal.load_asset(path)
    if a is None:
        raise RuntimeError("missing animation " + path)
    return a

def clip(path, rate=1.0, start=0.0, max_duration=0.0, blend=0.15):
    c = unreal.CharacterAnimClip()
    c.set_editor_property("sequence", seq(path))
    c.set_editor_property("play_rate", rate)
    c.set_editor_property("start_time", start)
    c.set_editor_property("max_duration", max_duration)
    c.set_editor_property("blend_in_time", blend)
    return c

def action(paths, rate=1.0, blend_in=0.15, blend_out=0.2):
    a = unreal.CharacterSlotAction()
    a.set_editor_property("variants", [seq(p) for p in paths])
    a.set_editor_property("play_rate", rate)
    a.set_editor_property("blend_in_time", blend_in)
    a.set_editor_property("blend_out_time", blend_out)
    return a

def run_dir(angle, path, native_speed):
    d = unreal.CharacterRunDirection()
    d.set_editor_property("angle", angle)
    d.set_editor_property("sequence", seq(path))
    d.set_editor_property("native_speed", native_speed)
    d.set_editor_property("body_yaw_offset", 0.0)
    return d

# The GASP land clips start 0.5 s in the air (root 490 cm up, falling) and touch the ground at 0.5 s (root Z = 0,
# measured 2026-10-28). The root is locked, so playing that part shows a fall pose on the ground: start at the impact.
LAND_IMPACT = 0.5

tools = unreal.AssetToolsHelpers.get_asset_tools()

# --- Data asset ---
da_path = DA_DIR + "/" + DA_NAME
ds = unreal.load_asset(da_path) if unreal.EditorAssetLibrary.does_asset_exist(da_path) else None
if ds is None:
    ds = tools.create_asset(DA_NAME, DA_DIR, unreal.CharacterAnimSet, unreal.DataAssetFactory())
    log("created " + da_path)

ds.set_editor_property("idle", clip(LOCO + "A_Player_Idle", blend=0.2))
# Native speeds = root motion speed of each GASP clip (verify_anims.py, 2026-10-28). Strafe clips are 361 cm/s:
# at 640 they play x1.77 (choice to validate; alternative = forward run turned with body_yaw_offset).
ds.set_editor_property("run_directions", [
    run_dir(0.0, LOCO + "A_Player_Run_F", 516.0),
    run_dir(45.0, LOCO + "A_Player_Run_FR", 516.0),
    run_dir(90.0, LOCO + "A_Player_Run_RR", 361.0),
    run_dir(135.0, LOCO + "A_Player_Run_BR", 310.0),
    run_dir(180.0, LOCO + "A_Player_Run_B", 310.0),
    run_dir(-135.0, LOCO + "A_Player_Run_BL", 310.0),
    run_dir(-90.0, LOCO + "A_Player_Run_LL", 361.0),
    run_dir(-45.0, LOCO + "A_Player_Run_FL", 516.0),
])
ds.set_editor_property("move_speed_threshold", 10.0)       # PLACEHOLDER
ds.set_editor_property("min_run_play_rate", 0.5)           # PLACEHOLDER
ds.set_editor_property("max_run_play_rate", 2.0)           # PLACEHOLDER
ds.set_editor_property("start_stop_blend_time", 0.1)       # PLACEHOLDER (instant start/stop)
ds.set_editor_property("direction_blend_time", 0.15)       # PLACEHOLDER
ds.set_editor_property("turn_around_clip", unreal.CharacterAnimClip())  # empty: the rotation alone (pivot clips are 3.2 s)
ds.set_editor_property("turn_left90", clip(LOCO + "A_Player_TurnInPlace_090_L", blend=0.2))
ds.set_editor_property("turn_right90", clip(LOCO + "A_Player_TurnInPlace_090_R", blend=0.2))
ds.set_editor_property("turn_left180", clip(LOCO + "A_Player_TurnInPlace_180_L", blend=0.2))
ds.set_editor_property("turn_right180", clip(LOCO + "A_Player_TurnInPlace_180_R", blend=0.2))
# Off: standing still the whole body faces the crosshair at once, as before the animations (designer, 2026-10-28:
# "rotation complete vers le viseur"). On = planted feet + turn clips while the view turns, full catch-up when it stops.
ds.set_editor_property("enable_turn_in_place", False)
ds.set_editor_property("turn_in_place_threshold", 70.0)    # PLACEHOLDER
ds.set_editor_property("turn_in_place180_threshold", 135.0)  # PLACEHOLDER
ds.set_editor_property("max_turn_in_place_lag", 170.0)     # PLACEHOLDER
ds.set_editor_property("turn_in_place_recovery_rate", 720.0)  # PLACEHOLDER
ds.set_editor_property("jump_start_stand", clip(LOCO + "A_Player_Jump_Start_Stand_Lfoot", max_duration=0.5, blend=0.1))  # PLACEHOLDER duration
ds.set_editor_property("jump_start_run", clip(LOCO + "A_Player_Jump_Start_Run_Lfoot", max_duration=0.5, blend=0.1))      # PLACEHOLDER duration
ds.set_editor_property("fall_loop", clip(LOCO + "A_Player_Fall_Loop", blend=0.2))
ds.set_editor_property("land_stand", clip(LOCO + "A_Player_Land_Stand_Light_Lfoot", start=LAND_IMPACT, max_duration=0.5, blend=0.05))  # PLACEHOLDER duration
ds.set_editor_property("land_run", clip(LOCO + "A_Player_Land_Run_Light_Lfoot", start=LAND_IMPACT, max_duration=0.4, blend=0.05))      # PLACEHOLDER duration
ds.set_editor_property("upper_body_slot", "UpperBody")
ds.set_editor_property("full_body_slot", "FullBody")
ds.set_editor_property("upper_body_root_bone", "spine_01")
ds.set_editor_property("upper_body_blend_depth", 2)        # PLACEHOLDER
ds.set_editor_property("lock_root_bone", True)
# Deathbolt = Mixamo 1H Magic Attack 01 (designer, 2026-10-28), split by cut_mixamo_attack01.py. Release at x1.3:
# the hand thrust peaks ~0.19 s after the cast ends. PLACEHOLDER rates and blends.
ds.set_editor_property("cast_loop", action([ANIM + "A_Player_Cast_OneHand_Loop_Attack01"], blend_in=0.3, blend_out=0.2))
ds.set_editor_property("cast_release", action([ANIM + "A_Player_Cast_OneHand_Release_Attack01"], rate=1.3, blend_in=0.08, blend_out=0.3))
ds.set_editor_property("hit_react_front", action([ANIM + "A_Player_HitReact_Small_Front"], blend_in=0.15, blend_out=0.2))
ds.set_editor_property("hit_react_right", action([ANIM + "A_Player_HitReact_Small_Right"], blend_in=0.15, blend_out=0.2))
ds.set_editor_property("hit_react_back", action([ANIM + "A_Player_HitReact_Small_Back"], blend_in=0.15, blend_out=0.2))
ds.set_editor_property("hit_react_left", action([ANIM + "A_Player_HitReact_Small_Left"], blend_in=0.15, blend_out=0.2))
ds.set_editor_property("hit_react_head", action([ANIM + "A_Player_HitReact_Small_Head"], blend_in=0.15, blend_out=0.2))
ds.set_editor_property("head_react_chance", 0.0)           # optional, off
ds.set_editor_property("stun", action([ANIM + "A_Player_Stun"], blend_in=0.2, blend_out=0.25))
unreal.EditorAssetLibrary.save_loaded_asset(ds, False)
log("saved " + da_path)

# --- Anim Blueprint (thin: parent class + AnimSet) ---
abp_path = ABP_DIR + "/" + ABP_NAME
abp = unreal.load_asset(abp_path) if unreal.EditorAssetLibrary.does_asset_exist(abp_path) else None
if abp is None:
    f = unreal.AnimBlueprintFactory()
    f.set_editor_property("target_skeleton", unreal.load_asset(SKELETON))
    f.set_editor_property("parent_class", unreal.LayeredCharacterAnimInstance)
    f.set_editor_property("preview_skeletal_mesh", unreal.load_asset(PREVIEW_MESH))
    abp = tools.create_asset(ABP_NAME, ABP_DIR, unreal.AnimBlueprint, f)
    log("created " + abp_path)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
abp_class = unreal.load_object(None, abp_path + "." + ABP_NAME + "_C")
cdo = unreal.get_default_object(abp_class)
cdo.set_editor_property("anim_set", ds)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp, False)
log("saved %s anim_set=%s" % (abp_path, unreal.get_default_object(abp_class).get_editor_property("anim_set")))

# --- Player Blueprint uses it ---
player_class = unreal.load_object(None, PLAYER_BP + ".BP_DTPlayerCharacter_C")
pcdo = unreal.get_default_object(player_class)
pcdo.set_editor_property("body_anim_class", abp_class)
player_bp = unreal.load_asset(PLAYER_BP)
unreal.BlueprintEditorLibrary.compile_blueprint(player_bp)
unreal.EditorAssetLibrary.save_loaded_asset(player_bp, False)
log("player BodyAnimClass=%s" % unreal.get_default_object(player_class).get_editor_property("body_anim_class"))
log("DONE")
