"""usage: make_retargeter.py <source mesh path> <suffix>  -> IK_<suffix> + RTG_<suffix>_to_Manny in /Game/DarkTouch/Animation/Retargeting"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dt_anim_lib as L
L.log("RTG %s" % L.make_retargeter(sys.argv[1], sys.argv[2]).get_path_name())
