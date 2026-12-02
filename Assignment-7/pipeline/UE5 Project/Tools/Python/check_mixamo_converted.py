"""Check staged Mixamo-converted clips: length, root/pelvis XY drift, local bone rotation vs reference pose."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
def pose_at(a, t, space):
    o = unreal.AnimPoseEvaluationOptions()
    o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    o.set_editor_property("extract_root_motion", False)
    return unreal.AnimPoseExtensions.get_anim_pose_at_time(a, t, o)
def ang(q1, q2):
    d = abs(q1.x*q2.x+q1.y*q2.y+q1.z*q2.z+q1.w*q2.w)
    return math.degrees(2*math.acos(min(1.0, d)))
mesh = L.load_asset(L.MANNY_MESH)
ref = unreal.AnimPoseExtensions
for folder in sys.argv[1:]:
    for ad in sorted(ar.get_assets_by_path(folder, recursive=True), key=lambda a: str(a.asset_name)):
        if str(ad.asset_class_path.asset_name) != "AnimSequence": continue
        a = ad.get_asset(); ln = a.get_play_length(); name = str(ad.asset_name)
        sk = a.get_skeleton().get_path_name().split('.')[0]
        res = []
        for b in ("root", "pelvis"):
            # max horizontal excursion from frame 0, and end drift
            n = unreal.AnimationLibrary.get_num_frames(a)
            p0 = pose_at(a, 0, 0)
            t0 = ref.get_bone_pose(p0, b, unreal.AnimPoseSpaces.WORLD).translation
            mx = 0; last = None
            for i in range(n):
                t = min(i/30.0, ln)
                tr = ref.get_bone_pose(pose_at(a, t, 0), b, unreal.AnimPoseSpaces.WORLD).translation
                mx = max(mx, ((tr.x-t0.x)**2+(tr.y-t0.y)**2)**.5); last = tr
            res.append("%s maxXY=%.1f endXY=(%.1f,%.1f) Z0=%.1f" % (b, mx, last.x-t0.x, last.y-t0.y, t0.z))
        rng = []
        for b in ("root", "pelvis"):
            xs=[];ys=[]
            for i in range(unreal.AnimationLibrary.get_num_frames(a)):
                tr = ref.get_bone_pose(pose_at(a, min(i/30.0, ln), 0), b, unreal.AnimPoseSpaces.LOCAL).translation
                xs.append(tr.x); ys.append(tr.y)
            rng.append("%s localXY range=(%.1f,%.1f)" % (b, max(xs)-min(xs), max(ys)-min(ys)))
        L.log("LOC %s %s" % (name, " | ".join(rng)))
        p0 = pose_at(a, 0, 0)
        odd = []
        bn = ref.get_bone_names(p0)
        for b in bn:
            q = ref.get_bone_pose(p0, b, unreal.AnimPoseSpaces.LOCAL).rotation
            r = ref.get_ref_bone_pose(p0, b, unreal.AnimPoseSpaces.LOCAL).rotation
            d = ang(q, r)
            if d > 100: odd.append("%s:%.0f" % (b, d))
        w = lambda b: ref.get_bone_pose(p0, b, unreal.AnimPoseSpaces.WORLD).translation
        pel = w("pelvis")
        side = "handR.y-pel=%.0f handL.y-pel=%.0f footR.y=%.0f footL.y=%.0f head.z-pel=%.0f" % (w("hand_r").y-pel.y, w("hand_l").y-pel.y, w("foot_r").y-pel.y, w("foot_l").y-pel.y, w("head").z-pel.z)
        L.log("ODD %s bones=%d %s | %s" % (name, len(bn), odd, side))
