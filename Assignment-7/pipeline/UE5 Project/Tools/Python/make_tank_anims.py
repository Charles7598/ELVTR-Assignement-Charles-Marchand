"""Tank animations (designer, 2026-11-12): the Guard's Mixamo sword-and-shield idle, run and a slash, re-exported from
Mixamo with "Character Arm-Space" at 90 to fit the Tank's build. Editor tooling only: every rule is in C++
(ULayeredCharacterAnimInstance), this script only fills data. Re-runnable.
  - imports SourceArt/Animation/Mixamo/Converted/TankSwordAndShield{Idle,Run,Slash}.UE.fbx onto SK_Mannequin as
    /Game/DarkTouch/Animation/Enemy/Tank/A_Tank_Idle, A_Tank_Run, A_Tank_Slash_01 (root locked)
  - DA_TankAnimSet: copy of DA_GuardAnimSet with the Tank's idle, and its run on forward and the two front diagonals
  - ABP_DTTank (thin: parent ULayeredCharacterAnimInstance, AnimSet = DA_TankAnimSet)
  - BP_DTEnemy_Tank: BodyAnimClass = ABP_DTTank, AttackAnimations = the Tank's slash (HitTime = fastest right hand)
usage: run_ue_python.ps1 -Script make_tank_anims.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

CONVERTED = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted"
ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Tank"
DA_DIR = "/Game/DarkTouch/Data"
ABP_DIR, ABP_NAME = "/Game/DarkTouch/Blueprints", "ABP_DTTank"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Tank"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
opts = unreal.AnimPoseEvaluationOptions()
W = unreal.AnimPoseSpaces.WORLD
L.use_legacy_fbx()
L.ensure_dir(ANIM_DIR)


def bone_at(anim, t, b):
    return unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts), b, W).translation


def import_clip(src, name):
    L.import_fbx_animation(CONVERTED + "/" + src, ANIM_DIR, name, L.MANNY_SKELETON)
    anim = L.load_asset(ANIM_DIR + "/" + name)
    anim.set_editor_property("enable_root_motion", False)
    anim.set_editor_property("force_root_lock", True)
    EAL.save_loaded_asset(anim, False)
    L.log("CLIP %s length %.2f s" % (name, anim.get_play_length()))
    return anim


idle = import_clip("TankSwordAndShieldIdle.UE.fbx", "A_Tank_Idle")

# --- the shield lower in the idle (designer, 2026-11-12: arms wide is good, but the shield hides the head). On every
# frame the left upper arm turns down around the shoulder by IDLE_SHIELD_LOWER_DEG (component space, about the lateral
# X axis: the arm is raised forward, +Y), and the forearm is compensated so it keeps its exact orientation: the shield
# moves down without tilting. Everything else in the clip is untouched.
IDLE_SHIELD_LOWER_DEG = 40.0


def lower_left_arm(anim, degrees):
    lib = unreal.AnimationLibrary
    n = lib.get_num_frames(anim)
    length = anim.get_play_length()
    turn = unreal.Transform(rotation=unreal.Rotator(roll=degrees, pitch=0.0, yaw=0.0))  # roll = about X; + = down here
    keys = {b: ([], [], []) for b in ("upperarm_l", "lowerarm_l")}
    drop = []
    for f in range(n):
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length * f / max(1, n - 1), opts)
        cs = {b: unreal.AnimPoseExtensions.get_bone_pose(pose, b, W) for b in ("clavicle_l", "upperarm_l", "lowerarm_l")}
        rot_only = lambda t: unreal.Transform(rotation=t.rotation.rotator())
        new_upper = rot_only(cs["upperarm_l"]) * turn  # the upper arm's rotation, then the turn (component space)
        upper_local = unreal.MathLibrary.make_relative_transform(new_upper, rot_only(cs["clavicle_l"])).rotation
        lower_local = unreal.MathLibrary.make_relative_transform(rot_only(cs["lowerarm_l"]), new_upper).rotation
        for b, q in (("upperarm_l", upper_local), ("lowerarm_l", lower_local)):
            local = lib.get_bone_pose_for_frame(anim, b, f, False)
            keys[b][0].append(local.translation)
            keys[b][1].append(q)
            keys[b][2].append(local.scale3d)
        if f == 0:
            elbow = cs["lowerarm_l"].translation - cs["upperarm_l"].translation
            new_elbow = unreal.MathLibrary.greater_greater_vector_rotator(elbow, turn.rotation.rotator())
            drop.append(elbow.z - new_elbow.z)
    ctrl = anim.controller
    ctrl.open_bracket("lower the shield", False)
    for b, (pos, rot, sc) in keys.items():
        ctrl.set_bone_track_keys(b, pos, rot, sc, False)
    ctrl.close_bracket(False)
    EAL.save_loaded_asset(anim, False)
    L.log("IDLE shield lowered %.0f deg on %d frames: elbow %.1f cm lower (Manny scale)" % (degrees, n, drop[0]))


elbow_before = bone_at(idle, 0.0, "lowerarm_l")
lower_left_arm(idle, IDLE_SHIELD_LOWER_DEG)
elbow_after = bone_at(idle, 0.0, "lowerarm_l")
L.log("IDLE check: elbow z %.1f -> %.1f, hand_l z %.1f, hand_r unchanged %s" % (elbow_before.z, elbow_after.z,
      bone_at(idle, 0.0, "hand_l").z, bone_at(idle, 0.0, "hand_r")))
run = import_clip("TankSwordAndShieldRun.UE.fbx", "A_Tank_Run")
slash = import_clip("TankSwordAndShieldSlash.UE.fbx", "A_Tank_Slash_01")

# --- run speed, as for the Guard: root travel, or for an in-place clip the planted foot's sliding speed (median)
length = run.get_play_length()
p0, p1 = bone_at(run, 0.0, "root"), bone_at(run, length, "root")
native = ((p1.x - p0.x) ** 2 + (p1.y - p0.y) ** 2) ** 0.5 / length
if native < 50.0:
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
        raise RuntimeError("A_Tank_Run: no planted-foot frames found, cannot measure its speed")
    speeds.sort()
    native = speeds[len(speeds) // 2]
L.log("RUN A_Tank_Run native speed %.0f cm/s" % native)

# --- the slash's hit: the moment the right hand moves fastest (the blade's swing)
length = slash.get_play_length()
steps = max(2, int(length * 60))
prev, best, best_t = None, -1.0, 0.0
for s in range(steps + 1):
    t = length * s / steps
    p = bone_at(slash, t, "hand_r")
    if prev is not None:
        speed = (p - prev).length() * steps / length
        if speed > best:
            best, best_t = speed, t
    prev = p
L.log("ATTACK A_Tank_Slash_01 length %.2f s, hand fastest at %.2f s (%.0f cm/s)" % (length, best_t, best))

# --- anim set: the Guard's, with the Tank's idle and run
da_path = DA_DIR + "/DA_TankAnimSet"
if not EAL.does_asset_exist(da_path):
    EAL.duplicate_asset(DA_DIR + "/DA_GuardAnimSet", da_path)
ds = L.load_asset(da_path)
c = unreal.CharacterAnimClip()
c.set_editor_property("sequence", idle)
c.set_editor_property("blend_in_time", 0.2)
ds.set_editor_property("idle", c)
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
L.log("SET idle %s runs %s" % (ds.get_editor_property("idle").get_editor_property("sequence").get_name(),
      [(d.get_editor_property("angle"), d.get_editor_property("sequence").get_name()) for d in dirs]))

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

# --- the Tank uses them
bp = L.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("BodyAnimClass", abp_class)
cdo.set_editor_property("AnimSlot", ds.get_editor_property("full_body_slot"))
cdo.set_editor_property("AttackAnimations", [unreal.DTEnemyAttackAnimation(animation=slash, hit_time=round(best_t, 2))])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("TANK BodyAnimClass %s AttackAnimations %s" % (cdo.get_editor_property("BodyAnimClass").get_name(),
      [(a.animation.get_name(), a.hit_time) for a in cdo.get_editor_property("AttackAnimations")]))
L.log("DONE make_tank_anims")
