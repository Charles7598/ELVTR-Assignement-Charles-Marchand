import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
ref = unreal.AnimPoseExtensions
for p in sys.argv[1:]:
    a = L.load_asset(p)
    o = unreal.AnimPoseEvaluationOptions(); o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(a, 0.0, o)
    w = lambda b: ref.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD).translation
    rp = lambda b: ref.get_ref_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD).translation
    L.log("FACE %s footR=(%.0f,%.0f) footL=(%.0f,%.0f) ballR-footR.x=%.0f | REF footR.y=%.0f ball-foot.x=%.0f" % (p.split('/')[-1], w("foot_r").x, w("foot_r").y, w("foot_l").x, w("foot_l").y, w("ball_r").x-w("foot_r").x, rp("foot_r").y, rp("ball_r").x-rp("foot_r").x))
