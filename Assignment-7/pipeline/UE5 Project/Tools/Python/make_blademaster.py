"""Blademaster armed and in the game (designer, 2026-11-12). Editor tooling only: the rules are in C++
(ADTEnemyCharacter charge attack and idle break, ADTEnemyAIController), this script fills data. Re-runnable.
  - SM_Blademaster_Greatsword (blade UP in the FBX: pommel 15-23 cm, two-handed grip 26-49 cm, guard 53-68 cm) in the
    right hand, high on the grip under the guard; the Mixamo great-sword clips bring the left hand below it
  - Mixamo great-sword clips onto SK_Mannequin, /Game/DarkTouch/Animation/Enemy/Blademaster/:
    A_Blademaster_Idle, A_Blademaster_IdleBreak (played now and then, 10-20 s of nothing happening), A_Blademaster_Run,
    A_Blademaster_Slash_01 (normal attack), A_Blademaster_SpinAttack (charge attack: launched running in,
    at the distance it covers by its hit; plays in place, the C++ moves him along its measured travel profile)
  - DA_BlademasterAnimSet (copy of the Guard's set), ABP_DTBlademaster, DA_Enemy_Blademaster (copy of the Guard's
    numbers, PLACEHOLDER; idle break 10-20 s)
  - BP_DTEnemy_Blademaster: child of BP_DTEnemy_Guard (its deaths, AI, sounds)
usage: run_ue_python.ps1 -Script make_blademaster.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L, dt_char_lib as C

ANIM_DIR = "/Game/DarkTouch/Animation/Enemy/Blademaster"
DATA_DIR = "/Game/DarkTouch/Data"
BP_DIR = "/Game/DarkTouch/Blueprints"
MESH = "/Game/DarkTouch/Characters/Blademaster/SKM_Blademaster_AR"
RTG = "/Game/DarkTouch/Characters/Blademaster/RTG_Manny_to_Blademaster"
GUARD_BP = BP_DIR + "/BP_DTEnemy_Guard"
SWORD_GRIP_Z = 43.0        # cm (FBX scale): the right hand high on the two-handed grip (26-49), just under the guard (53)
SWORD_SCALE = 1.5          # designer, 2026-11-12: 1.5x bigger (2.25 m); scaled around the grip, the hands stay on it
GRIP_ALONG_HAND = 0.75     # from the wrist (0) to the middle knuckle (1)
GRIP_INTO_PALM = 3.5       # cm toward the palm
IDLE_BREAK_MIN, IDLE_BREAK_MAX = 10.0, 20.0   # designer, 2026-11-12
EAL = C.EAL

# --- clips
idle = C.import_clip("BlademasterGreatSwordIdle.UE.fbx", ANIM_DIR, "A_Blademaster_Idle")
idle_break = C.import_clip("BlademasterGreatSwordIdleBreak.UE.fbx", ANIM_DIR, "A_Blademaster_IdleBreak")
run = C.import_clip("BlademasterGreatSwordRun.UE.fbx", ANIM_DIR, "A_Blademaster_Run")
slash = C.import_clip("BlademasterGreatSwordSlash.UE.fbx", ANIM_DIR, "A_Blademaster_Slash_01")
spin = C.import_clip("BlademasterGreatSwordHighSpinAttack.UE.fbx", ANIM_DIR, "A_Blademaster_SpinAttack", root_motion=True)

slash_hit, slash_speed = C.fastest_hand_time(slash)
spin_hit, spin_speed = C.fastest_hand_time(spin)
# The spin's forward travel, sampled while its root still moves; then it is root locked: the game's anim instance never
# moves a character, the C++ moves the Blademaster along this profile (ADTEnemyCharacter::TickChargeMove).
spin_len = spin.get_play_length()
p0 = C.bone_at(spin, 0.0, "root")
profile, best = [], 0.0
for s in range(int(spin_len * 30) + 1):
    t = min(spin_len, s / 30.0)
    p = C.bone_at(spin, t, "root")
    best = max(best, ((p.x - p0.x) ** 2 + (p.y - p0.y) ** 2) ** 0.5)  # forward only: never pulled back
    profile.append(unreal.Vector2D(round(t, 3), round(best, 1)))
spin_travel = next((v.y for v in reversed(profile) if v.x <= spin_hit), 0.0)
spin.set_editor_property("enable_root_motion", False)
spin.set_editor_property("force_root_lock", True)
EAL.save_loaded_asset(spin, False)
L.log("ATTACK slash hit %.2f s | spin hit %.2f s, travel by the hit %.0f cm (whole clip %.0f cm, %d samples)" % (
    slash_hit, spin_hit, spin_travel, profile[-1].y, len(profile)))

# --- greatsword in the right hand
sword = C.import_weapon("Blademaster_Greatsword", False)
body = L.load_asset(MESH)
ref = C.RefPose(body)
hand, fingers, radial, palm = ref.hand_frame("r")
grip = hand + (ref.pos("middle_01_r") - hand) * GRIP_ALONG_HAND + palm * GRIP_INTO_PALM
# Blade (+Z in the FBX) out of the thumb side, the edges along the fingers (X), as the Guard's sword.
# X along the back of the fingers, not along them: the first version faced backward (designer, 2026-11-12, W2-GP-42);
# this turns the greatsword 180 deg on its blade axis.
sword_rot = unreal.MathLibrary.make_rot_from_xz(fingers * -1.0, radial)
sword_world = unreal.Transform(grip - unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(0.0, 0.0, SWORD_GRIP_Z * SWORD_SCALE), sword_rot),
                               sword_rot, unreal.Vector(SWORD_SCALE, SWORD_SCALE, SWORD_SCALE))
sword_rel = unreal.MathLibrary.make_relative_transform(sword_world, ref.bone("hand_r"))
L.log("PLACE greatsword on hand_r %s" % sword_rel)

# --- data
anim_set = C.make_anim_set(DATA_DIR + "/DA_GuardAnimSet", DATA_DIR + "/DA_BlademasterAnimSet", idle, run)
abp_class = C.make_anim_blueprint(BP_DIR, "ABP_DTBlademaster", anim_set)
if not EAL.does_asset_exist(DATA_DIR + "/DA_Enemy_Blademaster"):
    EAL.duplicate_asset(DATA_DIR + "/DA_Enemy_Guard", DATA_DIR + "/DA_Enemy_Blademaster")
definition = L.load_asset(DATA_DIR + "/DA_Enemy_Blademaster")
definition.set_editor_property("DisplayName", unreal.Text("Blademaster"))
definition.set_editor_property("IdleBreakIntervalMin", IDLE_BREAK_MIN)
definition.set_editor_property("IdleBreakIntervalMax", IDLE_BREAK_MAX)
EAL.save_loaded_asset(definition, False)

# --- Blueprint: child of the Guard's
bp_path = BP_DIR + "/BP_DTEnemy_Blademaster"
if not EAL.does_asset_exist(bp_path):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", L.load_asset(GUARD_BP).generated_class())
    C.tools.create_asset("BP_DTEnemy_Blademaster", BP_DIR, unreal.Blueprint, factory)
bp = L.load_asset(bp_path)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("Definition", definition)
cdo.set_editor_property("VisualRetargeter", L.load_asset(RTG))  # before the mesh: a mesh without retargeter logs an error
cdo.set_editor_property("VisualBodyMesh", body)
cdo.set_editor_property("HeldItems", [unreal.DTHeldItem(mesh=sword, bone="hand_r", offset=sword_rel)])
cdo.set_editor_property("BodyAnimClass", abp_class)
cdo.set_editor_property("AnimSlot", anim_set.get_editor_property("full_body_slot"))
cdo.set_editor_property("AttackAnimations", [unreal.DTEnemyAttackAnimation(animation=slash, hit_time=round(slash_hit, 2))])
cdo.set_editor_property("ChargeAttack", unreal.DTEnemyChargeAttack(animation=spin, travel_profile=profile, hit_time=round(spin_hit, 2), travel_distance=round(spin_travel)))
cdo.set_editor_property("IdleBreakAnimations", [idle_break])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
ca = cdo.get_editor_property("ChargeAttack")
L.log("BP_DTEnemy_Blademaster attacks %s charge %s hit %.2f travel %.0f idle breaks %d" % (
    [a.animation.get_name() for a in cdo.get_editor_property("AttackAnimations")], ca.animation.get_name(), ca.hit_time,
    ca.travel_distance, len(cdo.get_editor_property("IdleBreakAnimations"))))
L.log("DONE make_blademaster")
