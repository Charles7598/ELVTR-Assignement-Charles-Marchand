"""Retarget the staged GASP (UEFN mannequin) clips onto DarkTouch's Manny (SK_Mannequin). Editor tooling only."""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

RTG = "/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin"
RIG_SRC = "/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin"
RIG_TGT = "/Game/Characters/UE5_Mannequins/Rigs/IK_UE5_Mannequin_Retarget"
SRC_MESH = "/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin"
OUT = "/Game/DarkTouch/Animation/Player/Locomotion"
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)

# 1. point the target IK rig and the retargeter at DarkTouch's own Manny mesh (skeleton SK_Mannequin)
tgt_mesh = L.load_asset(L.MANNY_MESH)
src_mesh = L.load_asset(SRC_MESH)
rig_t = L.load_asset(RIG_TGT)
rc = unreal.IKRigController.get_controller(rig_t)
L.log("TARGET RIG mesh before: %s" % rc.get_skeletal_mesh())
rc.set_skeletal_mesh(tgt_mesh)
L.log("TARGET RIG mesh after: %s" % rc.get_skeletal_mesh())
unreal.EditorAssetLibrary.save_loaded_asset(rig_t)
rtg = L.load_asset(RTG)
ctl = unreal.IKRetargeterController.get_controller(rtg)
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, tgt_mesh)
ctl.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, src_mesh)
unreal.EditorAssetLibrary.save_loaded_asset(rtg)

# 2. naming map: GASP clip -> generic action name
def target_name(n):
    m = re.match(r"M_Neutral_(.*)$", n)
    s = m.group(1)
    table = [
        (r"^Stand_Idle_Loop$", "Idle"),
        (r"^Run_Loop_(F|B|LL|LR|RL|RR|FL|FR|BL|BR)$", r"Run_\1"),
        (r"^Run_Pivot_F_B_(Lfoot|Rfoot)$", r"RunPivot_180_\1"),
        (r"^Run_Turn_(L|R)_180_(Lfoot|Rfoot)$", r"RunTurn_\1_180_\2"),
        (r"^Stand_Turn_(090|180)_(L|R)$", r"TurnInPlace_\1_\2"),
        (r"^Jump_F_Start_(Stand|Run)_(Lfoot|Rfoot)$", r"Jump_Start_\1_\2"),
        (r"^Jump_F_Off_Run_(Lfoot|Rfoot)$", r"Jump_OffRun_\1"),
        (r"^Jump_Loop_Fall$", "Fall_Loop"),
        (r"^Jump_F_Land_(Stand|Run)_Light_(Lfoot|Rfoot)$", r"Land_\1_Light_\2"),
        (r"^Run_Start_F_(Lfoot|Rfoot)$", r"RunStart_F_\1"),
        (r"^Run_Stop_F_(Lfoot|Rfoot)$", r"RunStop_F_\1"),
    ]
    for pat, rep in table:
        if re.match(pat, s):
            return "A_Player_" + re.sub(pat, rep, s)
    return None

assets = [a for a in ar.get_assets_by_path("/Game/Characters/UEFN_Mannequin/Animations", recursive=True) if str(a.asset_class_path.asset_name) == "AnimSequence"]
L.log("STAGED sequences: %d" % len(assets))
L.ensure_dir(OUT)
res = unreal.IKRetargetBatchOperation.duplicate_and_retarget(assets, src_mesh, tgt_mesh, rtg, "", "", "", "_rt", OUT, False, False, True)
L.log("RETARGET produced %d assets" % len(res))
for a in res:
    old = str(a.package_name)
    base = old.rsplit("/", 1)[1]
    srcn = base[:-3] if base.endswith("_rt") else base
    new = target_name(srcn)
    if new is None:
        L.log("NO NAME for %s" % old); continue
    ok = unreal.EditorAssetLibrary.rename_asset(old, OUT + "/" + new)
    L.log("RENAME %s -> %s ok=%s" % (base, new, ok))
unreal.EditorAssetLibrary.save_directory(OUT, only_if_is_dirty=False, recursive=True)
