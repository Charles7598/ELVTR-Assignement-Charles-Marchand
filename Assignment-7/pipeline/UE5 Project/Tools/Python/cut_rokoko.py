import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
SRC = "/Game/DarkTouch/Animation/Source/Rokoko/Rokoko_"
DST = "/Game/DarkTouch/Animation/Player/A_Player_Cast_OneHand_"
# (name, source clip, start s, end s) -- ranges chosen by hand-motion analysis (tools/analyze_motion.py); to be reviewed visually
CUTS = [
    ("Loop_A",    "MagicSnaps",    13.3, 15.2),
    ("Loop_B",    "DrStrangeMagic", 26.0, 27.0),
    ("Release_A", "MagicSnaps",    16.5, 17.55),
    ("Release_B", "MagicSnaps",    24.65, 25.95),
    ("Release_C", "MagicSnaps",    9.45, 11.4),
]
for name, clip, a, b in CUTS:
    d = L.cut_animation(SRC + clip, DST + name, a, b)
    L.log("CUT %s <- %s [%.2f,%.2f] len=%.3f" % (name, clip, a, b, d.get_play_length()))
