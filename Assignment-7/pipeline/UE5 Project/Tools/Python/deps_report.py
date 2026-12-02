"""Print hard /Game dependencies of every asset in folders, excluding other assets of the same folder set. usage: deps_report.py <folder>..."""
import sys, unreal
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
opts = unreal.AssetRegistryDependencyOptions()
for k, v in (("include_hard_package_references", True), ("include_soft_package_references", False), ("include_searchable_names", False), ("include_hard_management_references", False), ("include_soft_management_references", False)):
    opts.set_editor_property(k, v)
ext = {}
for folder in sys.argv[1:]:
    for ad in ar.get_assets_by_path(folder, recursive=True):
        for d in ar.get_dependencies(ad.package_name, opts) or []:
            d = str(d)
            if d.startswith("/Game/") and not any(d.startswith(f + "/") for f in sys.argv[1:]):
                ext.setdefault(d, set()).add(str(ad.asset_name))
for d, who in sorted(ext.items()):
    unreal.log("PY_EXT %s <- %d assets e.g. %s" % (d, len(who), sorted(who)[0]))
