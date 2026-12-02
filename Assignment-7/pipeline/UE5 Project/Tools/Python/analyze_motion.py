"""Dump per-frame hand/pelvis component-space positions of AnimSequences and print activity segments.
usage: analyze_motion.py <anim path> [<anim path> ...]   (env: none). Editor tooling only."""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

BONES = ["pelvis", "hand_r", "hand_l", "head"]

def sample(anim, fps=30.0):
    n = int(round(anim.get_play_length() * fps))
    out = []
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("evaluation_type", unreal.AnimDataEvalType.RAW)
    opts.set_editor_property("should_retarget", False)
    for i in range(n + 1):
        t = min(i / fps, anim.get_play_length())
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)
        row = {}
        for b in BONES:
            tr = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD)
            row[b] = (tr.translation.x, tr.translation.y, tr.translation.z)
        out.append(row)
    return out

def dist(a, b):
    return ((a[0]-b[0])**2 + (a[1]-b[1])**2 + (a[2]-b[2])**2) ** 0.5

for path in sys.argv[1:]:
    anim = L.load_asset(path)
    s = sample(anim)
    name = path.split("/")[-1]
    json.dump(s, open(os.environ.get("TEMP", ".") + "/motion_" + name + ".json", "w"))
    L.log("MOTION %s frames=%d" % (name, len(s)))
