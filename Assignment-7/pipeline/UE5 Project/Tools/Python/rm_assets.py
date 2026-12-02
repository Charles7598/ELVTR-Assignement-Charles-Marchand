import sys, unreal
for p in sys.argv[1:]:
    unreal.log("PY_RM %s %s" % (p, unreal.EditorAssetLibrary.delete_asset(p)))
