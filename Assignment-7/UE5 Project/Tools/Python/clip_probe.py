"""Imports FBX clips onto SK_Mannequin into a scratch folder and prints, per clip, its length and how far the root and
the pelvis travel (total and per quarter), to read a clip's built-in movement. Editor tooling only.
usage: run_ue_python.ps1 -Script clip_probe.py -ScriptArgs "<file name prefix in SourceArt/Animation/Mixamo/Converted>"
(editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

CONVERTED = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted"
DST = "/Game/DarkTouch/Tests/ClipProbe"
L.use_legacy_fbx()
opts = unreal.AnimPoseEvaluationOptions()
W = unreal.AnimPoseSpaces.WORLD
files = sorted(CONVERTED + "/" + f for f in os.listdir(CONVERTED) if f.startswith(sys.argv[1]) and f.endswith(".fbx"))
for i, fbx in enumerate(files):
    name = "Probe_%02d" % i
    L.import_fbx_animation(fbx, DST, name, L.MANNY_SKELETON)
    a = L.load_asset(DST + "/" + name)
    a.set_editor_property("enable_root_motion", True)
    length = a.get_play_length()
    def at(t, b):
        return unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(a, t, opts), b, W).translation
    line = []
    for b in ("root", "pelvis"):
        p0 = at(0.0, b)
        pts = [at(length * q / 4.0, b) for q in range(1, 5)]
        line.append("%s %s" % (b, " ".join("%.0f,%.0f" % (p.x - p0.x, p.y - p0.y) for p in pts)))
    L.log("CLIP %s len %.2f | %s" % (os.path.basename(fbx), length, " | ".join(line)))
    hands = {}
    for hb in ("hand_r", "hand_l"):
        steps = max(2, int(length * 60))
        prev, best, best_t = None, -1.0, 0.0
        for s in range(steps + 1):
            t = length * s / steps
            p = at(t, hb)
            if prev is not None:
                v = (p - prev).length() * steps / length
                if v > best:
                    best, best_t = v, t
            prev = p
        hands[hb] = (best_t, best)
    L.log("CLIP %s hands: right fastest %.2f s (%.0f cm/s), left fastest %.2f s (%.0f cm/s)" % (
        os.path.basename(fbx), hands["hand_r"][0], hands["hand_r"][1], hands["hand_l"][0], hands["hand_l"][1]))
