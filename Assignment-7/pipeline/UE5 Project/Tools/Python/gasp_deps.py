"""Run inside the GASP project (headless): print the hard-dependency closure (non /Engine, non /Script) of given packages."""
import sys, unreal
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
root = "/Game/Characters/UEFN_Mannequin/Animations/"
roots = []
for a in ar.get_assets_by_path("/Game/Characters/UEFN_Mannequin/Animations", recursive=True):
    n = str(a.asset_name)
    if n in sys.argv[1:]:
        roots.append(str(a.package_name))
roots += ["/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin"]
opts = unreal.AssetRegistryDependencyOptions()
opts.set_editor_property("include_hard_package_references", True)
opts.set_editor_property("include_soft_package_references", False)
opts.set_editor_property("include_searchable_names", False)
opts.set_editor_property("include_hard_management_references", False)
opts.set_editor_property("include_soft_management_references", False)
seen = {}
stack = list(roots)
while stack:
    p = stack.pop()
    if p in seen: continue
    seen[p] = True
    for d in (ar.get_dependencies(p, opts) or []):
        d = str(d)
        if d.startswith("/Game/") and d not in seen:
            stack.append(d)
import os
tot = 0
for p in sorted(seen):
    cls = ""
    ad = ar.get_assets_by_package_name(p)
    if ad: cls = str(ad[0].asset_class_path.asset_name)
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + p[len("/Game/"):] 
    sz = 0
    for ext in (".uasset", ".uexp", ".ubulk"):
        if os.path.exists(f + ext): sz += os.path.getsize(f + ext)
    tot += sz
    unreal.log("PY_DEP %s | %s | %d" % (p, cls, sz))
unreal.log("PY_TOTAL packages=%d bytes=%d" % (len(seen), tot))
