"""Rogue animations (designer, 2026-11-12). Editor tooling only: the rules are in C++ (ADTEnemyCharacter: follow-up
hits, charge attack), this script fills data. Re-runnable, always from the Mixamo FBX.
  - A_Rogue_Idle (Mixamo "Warrior Idle", cut by the designer): made seamless. The gap between the last and the first
    pose is spread over the last LOOP_BLEND_SECONDS (every bone ends on the first pose, the motion keeps going)
  - A_Rogue_Spin360 (Mixamo "Standing Melee Attack 360 Low"): one of his two attacks
  - A_Rogue_DoubleSlash: his other attack, two swings in one clip. The downward strike (right hand) in full, then from
    DOUBLE_SECOND_AT its mirror (left hand) on the upper body only, blended in over DOUBLE_BLEND_SECONDS; the legs
    (pelvis and below) keep the first strike's (a per-bone blend). Two hits: one per swing (FollowUpHitTimes)
  - A_Rogue_JumpAttack (Mixamo "Mutant Jump Attack"): his dash for now, as a charge attack (launched running in, at the
    distance it carries him by its hit; plays in place, the C++ moves him along its measured travel)
  - A_Rogue_Run (Mixamo "Mutant Run"), fingers closed on the sabres from the idle's fists
  - DA_RogueAnimSet (copy of the Guard's set, the Rogue's idle and run), ABP_DTRogue
usage: run_ue_python.ps1 -Script make_rogue_anims.py   (editor closed)"""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L, dt_char_lib as C

ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Rogue"
DATA_DIR = "/Game/DarkTouch/Data"
BP_DIR = "/Game/DarkTouch/Blueprints"
BP = BP_DIR + "/BP_DTEnemy_Rogue"
LOOP_BLEND_SECONDS = 0.5     # idle: the seam is spread over its last half second
DOUBLE_SECOND_AT = 0.95      # s into the first strike where the second (mirror) one starts (after its hit at 0.52)
DOUBLE_BLEND_SECONDS = 0.2   # blend from the first strike's upper body into the mirror's
EAL = C.EAL
lib = unreal.AnimationLibrary


# --- quaternion helpers (x, y, z, w), Hamilton product as FQuat
def qt(q):
    return (q.x, q.y, q.z, q.w)


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def qinv(a):
    return (-a[0], -a[1], -a[2], a[3])


def qlerp(a, b, t):
    """Normalised lerp on the short arc."""
    if sum(x * y for x, y in zip(a, b)) < 0.0:
        b = tuple(-x for x in b)
    q = tuple(x + (y - x) * t for x, y in zip(a, b))
    n = math.sqrt(sum(x * x for x in q)) or 1.0
    return tuple(x / n for x in q)


def qangle(a, b):
    d = abs(sum(x * y for x, y in zip(a, b)))
    return math.degrees(2.0 * math.acos(min(1.0, d)))


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def read_tracks(anim):
    """{bone: [local Transform per key]}"""
    n = lib.get_num_frames(anim)
    return {str(b): [lib.get_bone_pose_for_frame(anim, b, f, False) for f in range(n)] for b in lib.get_animation_track_names(anim)}


def write_tracks(anim, tracks, label):
    ctrl = anim.controller
    ctrl.open_bracket(label, False)
    for bone, keys in tracks.items():
        ctrl.set_bone_track_keys(bone, [k.translation for k in keys], [k.rotation for k in keys], [k.scale3d for k in keys], False)
    ctrl.close_bracket(False)
    EAL.save_loaded_asset(anim, False)


def make_transform(t, q, s):
    return unreal.Transform(location=t, rotation=unreal.Quat(*q).rotator(), scale=s)


def seam(tracks):
    return max(qangle(qt(k[0].rotation), qt(k[-1].rotation)) for k in tracks.values())


# --- idle, made seamless
idle = C.import_clip("RogueIdle.UE.fbx", ANIM_DIR, "A_Rogue_Idle")
tracks = read_tracks(idle)
n = len(next(iter(tracks.values())))
fps = (n - 1) / idle.get_play_length()
blend = max(2, int(round(LOOP_BLEND_SECONDS * fps)))
before = seam(tracks)
for bone, keys in tracks.items():
    first, last = keys[0], keys[-1]
    dq = qmul(qt(first.rotation), qinv(qt(last.rotation)))  # takes the last pose onto the first
    dt = first.translation - last.translation
    for i in range(blend):
        f = n - blend + i
        w = smooth((i + 1) / blend)
        k = keys[f]
        q = qmul(qlerp((0.0, 0.0, 0.0, 1.0), dq, w), qt(k.rotation))
        keys[f] = make_transform(k.translation + dt * w, q, k.scale3d)
write_tracks(idle, tracks, "seamless loop")
L.log("IDLE A_Rogue_Idle %d keys at %.0f fps: seam %.1f deg -> %.1f deg (spread over the last %d keys)" % (
    n, fps, before, seam(read_tracks(idle)), blend))

# --- run (Mixamo "Mutant Run"), hands closed on the sabres (designer, 2026-11-12: the clip runs with open hands).
# Every finger bone takes its idle pose (Warrior Idle: fists on the hilts) on every frame; arms and body are untouched.
FINGERS = ("thumb_", "index_", "middle_", "ring_", "pinky_")
run = C.import_clip("RogueRun.UE.fbx", ANIM_DIR, "A_Rogue_Run")
grip_pose = {b: k[0] for b, k in read_tracks(idle).items() if b.startswith(FINGERS)}
run_tracks = read_tracks(run)
closed = {b: [grip_pose[b]] * len(keys) for b, keys in run_tracks.items() if b in grip_pose}
write_tracks(run, closed, "grip the sabres")
L.log("RUN A_Rogue_Run %.2f s: %d finger bones closed on the hilts" % (run.get_play_length(), len(closed)))

# --- spin 360
spin = C.import_clip("RogueSpin360.UE.fbx", ANIM_DIR, "A_Rogue_Spin360")
spin_hit, _ = C.fastest_hand_time(spin, "hand_r")

# --- double strike: the strike, then its mirror on the upper body
first = C.import_clip("RogueSlashDown.UE.fbx", ANIM_DIR, "A_Rogue_SlashDown")
mirror = C.import_clip("RogueSlashDownMirror.UE.fbx", ANIM_DIR, "A_Rogue_SlashDownMirror")
hit1, _ = C.fastest_hand_time(first, "hand_r")
hit2_in_mirror, _ = C.fastest_hand_time(mirror, "hand_l")
ta, tb = read_tracks(first), read_tracks(mirror)
na, nb = len(next(iter(ta.values()))), len(next(iter(tb.values())))
fps = (na - 1) / first.get_play_length()
start = int(round(DOUBLE_SECOND_AT * fps))
blend = max(1, int(round(DOUBLE_BLEND_SECONDS * fps)))
total = start + nb
LOWER = ("root", "pelvis")
lower = lambda b: b in LOWER or b.startswith(("thigh_", "calf_", "foot_", "ball_", "ik_foot"))
double_path = ANIM_DIR + "/A_Rogue_DoubleSlash"
if EAL.does_asset_exist(double_path):
    EAL.delete_asset(double_path)
double = C.tools.duplicate_asset("A_Rogue_DoubleSlash", ANIM_DIR, first)
double.controller.open_bracket("length", False)
double.controller.set_number_of_frames(unreal.FrameNumber(total - 1), False)
double.controller.close_bracket(False)
out = {}
for bone, keys_a in ta.items():
    keys_b = tb.get(bone, keys_a)
    seq = []
    for f in range(total):
        a = keys_a[min(f, na - 1)]
        if lower(bone) or f < start:
            seq.append(a)
            continue
        b = keys_b[min(f - start, nb - 1)]
        w = smooth((f - start + 1) / blend)
        if w >= 1.0:
            seq.append(b)
        else:
            seq.append(make_transform(a.translation + (b.translation - a.translation) * w,
                                      qlerp(qt(a.rotation), qt(b.rotation), w), a.scale3d))
    out[bone] = seq
write_tracks(double, out, "double strike")
double.set_editor_property("enable_root_motion", False)
double.set_editor_property("force_root_lock", True)
EAL.save_loaded_asset(double, False)
hit2 = start / fps + hit2_in_mirror
L.log("DOUBLE A_Rogue_DoubleSlash %.2f s (%d keys): hits at %.2f s (right) and %.2f s (left), legs from the first strike" % (
    double.get_play_length(), total, hit1, hit2))

# --- jump attack: the dash for now, as a charge attack
jump = C.import_clip("RogueJumpAttack.UE.fbx", ANIM_DIR, "A_Rogue_JumpAttack", root_motion=True)
jump_hit, _ = C.fastest_hand_time(jump, "hand_r")
length = jump.get_play_length()
p0 = C.bone_at(jump, 0.0, "root")
profile, best = [], 0.0
for s in range(int(length * 30) + 1):
    t = min(length, s / 30.0)
    p = C.bone_at(jump, t, "root")
    best = max(best, ((p.x - p0.x) ** 2 + (p.y - p0.y) ** 2) ** 0.5)
    profile.append(unreal.Vector2D(round(t, 3), round(best, 1)))
jump_travel = next((v.y for v in reversed(profile) if v.x <= jump_hit), 0.0)
jump.set_editor_property("enable_root_motion", False)
jump.set_editor_property("force_root_lock", True)
EAL.save_loaded_asset(jump, False)
L.log("JUMP A_Rogue_JumpAttack hit %.2f s, travel by the hit %.0f cm (whole clip %.0f cm)" % (jump_hit, jump_travel, profile[-1].y))

# --- anim set: the Guard's, with the Rogue's idle and run (forward and front diagonals), anim Blueprint
anim_set = C.make_anim_set(DATA_DIR + "/DA_GuardAnimSet", DATA_DIR + "/DA_RogueAnimSet", idle, run)
abp_class = C.make_anim_blueprint(BP_DIR, "ABP_DTRogue", anim_set)

# --- the Rogue uses them
bp = L.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("BodyAnimClass", abp_class)
cdo.set_editor_property("AnimSlot", anim_set.get_editor_property("full_body_slot"))
cdo.set_editor_property("AttackAnimations", [
    unreal.DTEnemyAttackAnimation(animation=spin, hit_time=round(spin_hit, 2)),
    unreal.DTEnemyAttackAnimation(animation=double, hit_time=round(hit1, 2), follow_up_hit_times=[round(hit2, 2)])])
cdo.set_editor_property("ChargeAttack", unreal.DTEnemyChargeAttack(animation=jump, travel_profile=profile,
                        hit_time=round(jump_hit, 2), travel_distance=round(jump_travel)))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("ROGUE attacks %s charge %s (%.0f cm) idle %s" % (
    [(a.animation.get_name(), a.hit_time, list(a.follow_up_hit_times)) for a in cdo.get_editor_property("AttackAnimations")],
    cdo.get_editor_property("ChargeAttack").animation.get_name(), cdo.get_editor_property("ChargeAttack").travel_distance,
    anim_set.get_editor_property("idle").get_editor_property("sequence").get_name()))
L.log("DONE make_rogue_anims")
