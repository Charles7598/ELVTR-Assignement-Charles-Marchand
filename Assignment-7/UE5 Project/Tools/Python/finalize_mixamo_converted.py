"""Duplicate chosen staged Mixamo-converted clips to final A_Player_* names (optional root XY lock, off by default), delete staging."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
ST = "/Game/DarkTouch/Animation/Player/_Staging/Stg_"
DST = "/Game/DarkTouch/Animation/Player"
MAP = {
 "A_Player_HitReact_Small_Front": "StandingReactSmallFromFront",
 "A_Player_HitReact_Small_Left": "StandingReactSmallFromLeft",
 "A_Player_HitReact_Small_Right": "StandingReactSmallFromRight_v1",
 "A_Player_HitReact_Small_Back": "StandingReactSmallFromBack",
 "A_Player_HitReact_Small_Head": "StandingReactSmallFromHeadshot",
 "A_Player_Stun": "DizzyIdle",
 "A_Player_Cast_OneHand_Spell_01": "Standing1HCastSpell01",
 "A_Player_Cast_OneHand_Attack_01": "Standing1HMagicAttack01",
 "A_Player_Cast_OneHand_Attack_02": "Standing1HMagicAttack02",
 "A_Player_Cast_OneHand_Attack_03": "Standing1HMagicAttack03",
}
LOCK = False  # locking root XY makes the planted feet slide (measured): keep the sway, flag it
ref = unreal.AnimPoseExtensions
def xy_excursion(a, bone):
    o = unreal.AnimPoseEvaluationOptions(); o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    o.set_editor_property("extract_root_motion", False)
    ln = a.get_play_length(); n = unreal.AnimationLibrary.get_num_frames(a)
    t0 = ref.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(a, 0, o), bone, unreal.AnimPoseSpaces.WORLD).translation
    mx = 0
    for i in range(n):
        t = ref.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(a, min(i/30.0, ln), o), bone, unreal.AnimPoseSpaces.WORLD).translation
        mx = max(mx, ((t.x-t0.x)**2 + (t.y-t0.y)**2) ** .5)
    return mx
tools = unreal.AssetToolsHelpers.get_asset_tools()
for final, src in MAP.items():
    dst = DST + "/" + final
    if unreal.EditorAssetLibrary.does_asset_exist(dst):
        unreal.EditorAssetLibrary.delete_asset(dst)
    a = tools.duplicate_asset(final, DST, L.load_asset(ST + src))
    before = xy_excursion(a, "root")
    fb = (xy_excursion(a, "foot_l"), xy_excursion(a, "foot_r"))
    locked = False
    if LOCK and before > 5.0:
        L.lock_bone_horizontal(a, "root"); locked = True
    after = xy_excursion(a, "root")
    fa = (xy_excursion(a, "foot_l"), xy_excursion(a, "foot_r"))
    unreal.EditorAssetLibrary.save_loaded_asset(a)
    L.log("FINAL %s from=%s len=%.3f frames=%d rootXY before=%.1f locked=%s after=%.1f feetXY before=(%.1f,%.1f) after=(%.1f,%.1f) rootmotion=%s" % (
        final, src, a.get_play_length(), unreal.AnimationLibrary.get_num_frames(a), before, locked, after, fb[0], fb[1], fa[0], fa[1], a.get_editor_property("enable_root_motion")))
unreal.EditorAssetLibrary.delete_directory(DST + "/_Staging")
L.log("STAGING deleted=%s" % (not unreal.EditorAssetLibrary.does_directory_exist(DST + "/_Staging")))
