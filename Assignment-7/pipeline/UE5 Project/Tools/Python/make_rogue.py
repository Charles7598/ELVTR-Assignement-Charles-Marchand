"""Rogue in the game with his two blades (designer, 2026-11-12). Editor tooling only. Re-runnable.
  - SM_Rogue_Sword (a curved 60 cm sabre, blade UP in the FBX: the grip at the bottom, 0-15 cm, about 4 cm to the side
    of the blade's root; guard 16-21 cm) in each hand, the blade out of the thumb side
  - DA_Enemy_Rogue: a copy of DA_Enemy_Guard (PLACEHOLDER: the Rogue's numbers are not decided)
  - BP_DTEnemy_Rogue: child of BP_DTEnemy_Guard (the Guard's animations until the Rogue's arrive), AccuRIG body
usage: run_ue_python.ps1 -Script make_rogue.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L, dt_char_lib as C

DATA_DIR = "/Game/DarkTouch/Data"
BP_DIR = "/Game/DarkTouch/Blueprints"
MESH = "/Game/DarkTouch/Characters/Rogue/SKM_Rogue_AR"
RTG = "/Game/DarkTouch/Characters/Rogue/RTG_Manny_to_Rogue"
GUARD_BP = BP_DIR + "/BP_DTEnemy_Guard"
SWORD_GRIP = unreal.Vector(4.0, 0.0, 8.0)  # cm, sword space (FBX scale): the middle of the grip (beside the blade's root)
SWORD_SCALE = 1.5          # designer, 2026-11-12 (W2-GP-43): 1.5x (90 cm); scaled around the grip
GRIP_ALONG_HAND = 0.75     # from the wrist (0) to the middle knuckle (1)
GRIP_INTO_PALM = 3.0       # cm toward the palm
EAL = C.EAL

sword = C.import_weapon("Rogue_Sword", False)
body = L.load_asset(MESH)
ref = C.RefPose(body)
held = []
for side in ("r", "l"):
    hand, fingers, radial, palm = ref.hand_frame(side)
    grip = hand + (ref.pos("middle_01_" + side) - hand) * GRIP_ALONG_HAND + palm * GRIP_INTO_PALM
    # Blade (+Z) out of the thumb side; X along the back of the fingers: the first version faced backward (designer,
    # 2026-11-12, W2-GP-43), this turns the sabre 180 deg on its blade axis so its curve and edge face forward.
    rot = unreal.MathLibrary.make_rot_from_xz(fingers * -1.0, radial)
    world = unreal.Transform(grip - unreal.MathLibrary.greater_greater_vector_rotator(SWORD_GRIP * SWORD_SCALE, rot), rot,
                             unreal.Vector(SWORD_SCALE, SWORD_SCALE, SWORD_SCALE))
    rel = unreal.MathLibrary.make_relative_transform(world, ref.bone("hand_" + side))
    held.append(unreal.DTHeldItem(mesh=sword, bone="hand_" + side, offset=rel))
    L.log("PLACE rogue sword on hand_%s %s" % (side, rel))

if not EAL.does_asset_exist(DATA_DIR + "/DA_Enemy_Rogue"):
    EAL.duplicate_asset(DATA_DIR + "/DA_Enemy_Guard", DATA_DIR + "/DA_Enemy_Rogue")
definition = L.load_asset(DATA_DIR + "/DA_Enemy_Rogue")
definition.set_editor_property("DisplayName", unreal.Text("Rogue"))
EAL.save_loaded_asset(definition, False)

bp_path = BP_DIR + "/BP_DTEnemy_Rogue"
if not EAL.does_asset_exist(bp_path):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", L.load_asset(GUARD_BP).generated_class())
    C.tools.create_asset("BP_DTEnemy_Rogue", BP_DIR, unreal.Blueprint, factory)
bp = L.load_asset(bp_path)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("Definition", definition)
cdo.set_editor_property("VisualRetargeter", L.load_asset(RTG))  # before the mesh: a mesh without retargeter logs an error
cdo.set_editor_property("VisualBodyMesh", body)
cdo.set_editor_property("HeldItems", held)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("BP_DTEnemy_Rogue HeldItems %d attacks %s" % (len(cdo.get_editor_property("HeldItems")),
      [a.animation.get_name() for a in cdo.get_editor_property("AttackAnimations")]))
L.log("DONE make_rogue")
