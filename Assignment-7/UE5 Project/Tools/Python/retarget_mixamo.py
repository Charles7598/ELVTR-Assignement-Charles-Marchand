"""Mixamo -> DarkTouch Manny: IK rig + retargeter, batch retarget, in-place fix. Run after import_mixamo.py. Editor tooling only.
Large reacts are never retargeted (designer: damage feedback must never push the character back)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
SRC = "/Game/DarkTouch/Animation/Source/Mixamo"
OUT = "/Game/DarkTouch/Animation/Player"
FINAL = {  # imported asset -> generic final name (the _v2 variants are candidates for the same clip)
 "Mixamo_React_Small_Front": "A_Player_HitReact_Small_Front",
 "Mixamo_React_Small_Left": "A_Player_HitReact_Small_Left",
 "Mixamo_React_Small_Right": "A_Player_HitReact_Small_Right",
 "Mixamo_React_Small_Back": "A_Player_HitReact_Small_Back",
 "Mixamo_React_Small_Head": "A_Player_HitReact_Small_Head",
 "Mixamo_Dizzy_Idle": "A_Player_Stun",
 "Mixamo_Cast_1H_Spell_01": "A_Player_Cast_OneHand_Spell_01",
 "Mixamo_Cast_1H_Attack_01": "A_Player_Cast_OneHand_Attack_01",
 "Mixamo_Cast_1H_Attack_02": "A_Player_Cast_OneHand_Attack_02",
 "Mixamo_Cast_1H_Attack_03": "A_Player_Cast_OneHand_Attack_03",
}
IN_PLACE_TOL = 5.0  # cm of horizontal Hips drift tolerated
ar = unreal.AssetRegistryHelpers.get_asset_registry(); ar.search_all_assets(True)
rtg = L.make_retargeter(SRC + "/SKM_Mixamo", "Mixamo")
src_mesh = L.load_asset(SRC + "/SKM_Mixamo"); tgt_mesh = L.load_asset(L.MANNY_MESH)
def drift(a):
    n = unreal.AnimationLibrary.get_num_frames(a)
    t0 = unreal.AnimationLibrary.get_bone_pose_for_frame(a, "Hips", 0, False).translation
    mx = 0.0
    for f in range(n):
        t = unreal.AnimationLibrary.get_bone_pose_for_frame(a, "Hips", f, False).translation
        mx = max(mx, ((t.x - t0.x) ** 2 + (t.y - t0.y) ** 2) ** 0.5)
    return mx
sel = []
for name in FINAL:
    ad = ar.get_asset_by_object_path(SRC + "/" + name + "." + name)
    if not ad.is_valid(): L.log("MISSING %s" % name); continue
    sel.append(ad)
    a = ad.get_asset()
    d = drift(a)
    L.log("SOURCE DRIFT %s horizontal=%.1f cm" % (name, d))
    if d > IN_PLACE_TOL:
        L.lock_bone_horizontal(a, "Hips"); L.log("  -> Hips horizontal locked")
res = unreal.IKRetargetBatchOperation.duplicate_and_retarget(sel, src_mesh, tgt_mesh, rtg, "", "", "", "_rt", OUT, False, False, True)
for a in res:
    old = str(a.package_name); base = old.rsplit("/", 1)[1][:-3]
    L.log("RENAME %s -> %s ok=%s" % (base, FINAL[base], unreal.EditorAssetLibrary.rename_asset(old, OUT + "/" + FINAL[base])))
unreal.EditorAssetLibrary.save_directory(OUT, only_if_is_dirty=False, recursive=True)
