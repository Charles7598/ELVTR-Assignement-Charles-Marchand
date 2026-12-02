"""Guard animation set (designer, 2026-11-11): the Guard stands in the Mixamo "Sword And Shield Idle" (hand closed on
the sword) instead of the Manny combat idle. Editor tooling only: every rule is in C++ (ULayeredCharacterAnimInstance,
GameSystems/CharacterAnimation), this script only fills data. Re-runnable.
  - imports SourceArt/Animation/Mixamo/Converted/SwordAndShieldIdle.UE.fbx onto SK_Mannequin as
    /Game/DarkTouch/Animation/Enemy/Guard/A_Guard_Idle (root locked)
  - /Game/DarkTouch/Data/DA_GuardAnimSet: copy of DA_PlayerAnimSet (runs, jumps, turns: the Guard runs at the player's
    640 cm/s) with the Guard idle, no cast / hit react / stun entries (the Guard plays its own swings and hit react)
  - /Game/DarkTouch/Blueprints/ABP_DTGuard (thin: parent ULayeredCharacterAnimInstance, AnimSet = DA_GuardAnimSet)
  - BP_DTEnemy_Guard: BodyAnimClass = ABP_DTGuard, AnimSlot = the anim set's full-body slot
usage: run_ue_python.ps1 -Script make_guard_animset.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

CONVERTED = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted"
ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Guard"
PLAYER_DA = "/Game/DarkTouch/Data/DA_PlayerAnimSet"
DA_DIR, DA_NAME = "/Game/DarkTouch/Data", "DA_GuardAnimSet"
ABP_DIR, ABP_NAME = "/Game/DarkTouch/Blueprints", "ABP_DTGuard"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
L.use_legacy_fbx()

# --- idle
L.import_fbx_animation(CONVERTED + "/SwordAndShieldIdle.UE.fbx", ANIM_DIR, "A_Guard_Idle", L.MANNY_SKELETON)
idle = L.load_asset(ANIM_DIR + "/A_Guard_Idle")
idle.set_editor_property("enable_root_motion", False)
idle.set_editor_property("force_root_lock", True)
EAL.save_loaded_asset(idle, False)
L.log("IDLE A_Guard_Idle length %.2f s" % idle.get_play_length())

# --- data asset
da_path = DA_DIR + "/" + DA_NAME
if not EAL.does_asset_exist(da_path):
    EAL.duplicate_asset(PLAYER_DA, da_path)
ds = L.load_asset(da_path)
c = unreal.CharacterAnimClip()
c.set_editor_property("sequence", idle)
c.set_editor_property("blend_in_time", 0.2)
ds.set_editor_property("idle", c)
# --- run (designer, 2026-11-11): the Mixamo "Sword And Shield Run" forward and on the two front diagonals (body
# turned toward the movement, as the player's diagonals); sideways and backward keep the player's clips.
L.import_fbx_animation(CONVERTED + "/SwordAndShieldRun.UE.fbx", ANIM_DIR, "A_Guard_Run", L.MANNY_SKELETON)
run = L.load_asset(ANIM_DIR + "/A_Guard_Run")
length = run.get_play_length()
opts = unreal.AnimPoseEvaluationOptions()
p0 = unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(run, 0.0, opts), "root", unreal.AnimPoseSpaces.WORLD).translation
p1 = unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(run, length, opts), "root", unreal.AnimPoseSpaces.WORLD).translation
native = ((p1.x - p0.x) ** 2 + (p1.y - p0.y) ** 2) ** 0.5 / length
if native < 50.0:
    # In-place clip (Mixamo "In Place"): the speed it was authored at is how fast the planted foot slides back.
    # Planted = the lower foot, within 3 cm of its lowest height; average its horizontal speed over those frames.
    steps = max(2, int(length * 120))
    feet = {"ball_l": [], "ball_r": []}
    for s in range(steps + 1):
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(run, length * s / steps, opts)
        for b in feet:
            feet[b].append(unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD).translation)
    floor = min(p.z for b in feet for p in feet[b])
    speeds = []
    dt = length / steps
    for s in range(steps):
        low = min(feet, key=lambda b: feet[b][s].z)
        a, b2 = feet[low][s], feet[low][s + 1]
        if a.z <= floor + 3.0 and b2.z <= floor + 3.0:
            speeds.append(((b2.x - a.x) ** 2 + (b2.y - a.y) ** 2) ** 0.5 / dt)
    if len(speeds) < 4:
        raise RuntimeError("A_Guard_Run: no planted-foot frames found, cannot measure its speed")
    speeds.sort()
    native = speeds[len(speeds) // 2]  # median: ignores the touch-down and lift-off frames
    L.log("RUN in place: planted-foot speed %.0f cm/s over %d frames" % (native, len(speeds)))
run.set_editor_property("enable_root_motion", False)
run.set_editor_property("force_root_lock", True)
EAL.save_loaded_asset(run, False)
L.log("RUN A_Guard_Run length %.2f s, root speed %.0f cm/s" % (length, native))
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
L.log("RUN directions %s" % [(d.get_editor_property("angle"), d.get_editor_property("sequence").get_name()) for d in dirs])

ds.set_editor_property("enable_turn_in_place", False)  # the AI turns the Guard: the whole body follows at once
ds.set_editor_property("cast_montage", None)
for name in ("cast_loop", "cast_release", "hit_react_front", "hit_react_right", "hit_react_back", "hit_react_left",
             "hit_react_head", "stun"):
    ds.set_editor_property(name, unreal.CharacterSlotAction())
ds.set_editor_property("head_react_chance", 0.0)
EAL.save_loaded_asset(ds, False)

# --- thin anim Blueprint
abp_path = ABP_DIR + "/" + ABP_NAME
abp = L.load_asset(abp_path) if EAL.does_asset_exist(abp_path) else None
if abp is None:
    f = unreal.AnimBlueprintFactory()
    f.set_editor_property("target_skeleton", L.load_asset(L.MANNY_SKELETON))
    f.set_editor_property("parent_class", unreal.LayeredCharacterAnimInstance)
    f.set_editor_property("preview_skeletal_mesh", L.load_asset(L.MANNY_MESH))
    abp = tools.create_asset(ABP_NAME, ABP_DIR, unreal.AnimBlueprint, f)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
abp_class = unreal.load_object(None, abp_path + "." + ABP_NAME + "_C")
unreal.get_default_object(abp_class).set_editor_property("anim_set", ds)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
EAL.save_loaded_asset(abp, False)

# --- the Guard uses it
bp = L.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("BodyAnimClass", abp_class)
cdo.set_editor_property("AnimSlot", ds.get_editor_property("full_body_slot"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("GUARD BodyAnimClass %s AnimSlot %s" % (cdo.get_editor_property("BodyAnimClass"), cdo.get_editor_property("AnimSlot")))
L.log("DONE make_guard_animset")
