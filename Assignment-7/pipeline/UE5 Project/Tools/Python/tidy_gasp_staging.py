"""Move the reusable retarget assets out of the GASP-path staging folders, then delete the staged GASP clips + empty staging folders."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
E = unreal.EditorAssetLibrary
RET = "/Game/DarkTouch/Animation/Retargeting"
SRC = "/Game/DarkTouch/Animation/Source/GASP"
L.ensure_dir(RET); L.ensure_dir(SRC)
moves = [
 ("/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin", RET + "/RTG_UEFN_to_Manny"),
 ("/Game/Characters/UE5_Mannequins/Rigs/IK_UE5_Mannequin_Retarget", RET + "/IK_Manny_Retarget"),
 ("/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin", RET + "/IK_UEFN_Mannequin"),
 ("/Game/Characters/UEFN_Mannequin/Rigs/MDT_UEFN_Mannequin", RET + "/MDT_UEFN_Mannequin"),
 ("/Game/Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin", SRC + "/SK_UEFN_Mannequin"),
 ("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin", SRC + "/SKM_UEFN_Mannequin"),
 ("/Game/Misc/SandboxAnimCurveCompressionSettings", SRC + "/SandboxAnimCurveCompressionSettings"),
]
for a, b in moves:
    L.log("MOVE %s -> %s ok=%s" % (a, b, E.rename_asset(a, b)))
for d in ("/Game/Characters/UEFN_Mannequin", "/Game/Characters/UE5_Mannequins", "/Game/Misc"):
    if E.does_directory_exist(d):
        L.log("DELETE %s ok=%s" % (d, E.delete_directory(d)))
