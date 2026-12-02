import sys, unreal
# usage: list_assets.py /Game/Path [class filter]
args = sys.argv[1:] or ["/Game/Characters"]
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
for p in args:
    for a in ar.get_assets_by_path(p, recursive=True):
        unreal.log("PY_ASSET %s %s" % (a.asset_class_path.asset_name, a.package_name))
