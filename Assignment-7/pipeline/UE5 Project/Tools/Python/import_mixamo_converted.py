"""Import Mixamo-Converter FBX (already Manny skeleton) as animations onto SK_Mannequin into a staging folder.
Editor tooling only."""
import sys, os, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
SRC = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo/Converted"
DST = "/Game/DarkTouch/Animation/Player/_Staging"
L.use_legacy_fbx()
for f in sorted(glob.glob(SRC + "/*.fbx")):
    stem = os.path.basename(f).replace(".UE.fbx", "").replace("(1)", "_v1")
    res = L.import_fbx_animation(f, DST, "Stg_" + stem, L.MANNY_SKELETON)
    L.log("IMPORTED %s -> %s" % (os.path.basename(f), res))
