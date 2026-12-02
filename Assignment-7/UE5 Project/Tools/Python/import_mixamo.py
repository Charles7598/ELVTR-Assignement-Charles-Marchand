"""Import the Mixamo clips: 1) a 'With Skin' FBX creates the Mixamo skeleton + SKM_Mixamo, 2) every skin-less FBX is imported on it.
usage: import_mixamo.py "<skinned fbx file name inside SourceArt/Animation/Mixamo>"
Editor tooling only. Mixamo licence: free use in games, raw files must not be redistributed (git stays private)."""
import sys, os, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
SRC = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/Animation/Mixamo"
DST = "/Game/DarkTouch/Animation/Source/Mixamo"
# file stem -> asset name. '(1)' files are a second download of the same clip (maybe a different In Place setting): kept as _v2 to compare.
NAMES = {
 "Standing React Small From Front": "Mixamo_React_Small_Front",
 "Standing React Small From Left": "Mixamo_React_Small_Left",
 "Standing React Small From Left (1)": "Mixamo_React_Small_Left_v2",
 "Standing React Small From Right": "Mixamo_React_Small_Right",
 "Standing React Small From Right (1)": "Mixamo_React_Small_Right_v2",
 "Standing React Small From Back": "Mixamo_React_Small_Back",
 "Standing React Small From Back (1)": "Mixamo_React_Small_Back_v2",
 "Standing React Small From Headshot": "Mixamo_React_Small_Head",
 "Dizzy Idle": "Mixamo_Dizzy_Idle",
 "Standing 1H Cast Spell 01": "Mixamo_Cast_1H_Spell_01",
 "Standing 1H Magic Attack 01": "Mixamo_Cast_1H_Attack_01",
 "Standing 1H Magic Attack 02": "Mixamo_Cast_1H_Attack_02",
 "Standing 1H Magic Attack 03": "Mixamo_Cast_1H_Attack_03",
}  # Large reacts and 2H magic are deliberately not imported (designer: no knock-back reacts; one-hand casts only)
L.use_legacy_fbx()
skinned = sys.argv[1]
res = L.import_fbx_with_skeleton(SRC + "/" + skinned, DST, "SKM_Mixamo")
L.log("SKELETON IMPORT %s" % (res,))
skel = None
for p in res:
    a = unreal.EditorAssetLibrary.load_asset(p.split(".")[0])
    if isinstance(a, unreal.SkeletalMesh): skel = a.skeleton.get_path_name().split(".")[0]
L.log("MIXAMO SKELETON %s" % skel)
for stem, name in NAMES.items():
    f = SRC + "/" + stem + ".fbx"
    if not os.path.exists(f): L.log("MISSING %s" % f); continue
    r = L.import_fbx_animation(f, DST, name, skel)
    L.log("IMPORTED %s -> %s" % (stem, r))
