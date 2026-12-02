import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import os, glob, dt_anim_lib as L
SRC = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Rokoko/MagicPack/UE5Manny"
DST = "/Game/DarkTouch/Animation/Source/Rokoko"
L.use_legacy_fbx()
for f in sorted(glob.glob(SRC + "/*.fbx")):
    stem = os.path.splitext(os.path.basename(f))[0].replace("_ue5", "")
    name = "Rokoko_" + stem
    res = L.import_fbx_animation(f, DST, name, L.MANNY_SKELETON)
    L.log("IMPORTED %s -> %s" % (os.path.basename(f), res))
    for p in res:
        L.log("INFO %s" % (L.anim_info(p.split('.')[0]),))
