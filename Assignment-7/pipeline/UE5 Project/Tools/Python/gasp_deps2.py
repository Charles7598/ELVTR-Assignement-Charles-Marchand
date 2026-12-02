import sys, unreal
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
opts = unreal.AssetRegistryDependencyOptions()
for k, v in (("include_hard_package_references", True), ("include_soft_package_references", False), ("include_searchable_names", False), ("include_hard_management_references", False), ("include_soft_management_references", False)):
    opts.set_editor_property(k, v)
want = set(sys.argv[1:])
direct = {}
for a in ar.get_assets_by_path("/Game/Characters/UEFN_Mannequin/Animations", recursive=True):
    if str(a.asset_name) in want:
        for d in ar.get_dependencies(a.package_name, opts) or []:
            d = str(d)
            if d.startswith("/Game/"): direct[d] = direct.get(d, 0) + 1
for d, c in sorted(direct.items()):
    unreal.log("PY_DIRECT %s x%d" % (d, c))
# closure of support assets
support = ["/Game/Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin", "/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin", "/Game/Characters/UEFN_Mannequin/Rigs/MDT_UEFN_Mannequin",
           "/Game/Characters/UE5_Mannequins/Rigs/IK_UE5_Mannequin_Retarget", "/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin", "/Game/Misc/SandboxAnimCurveCompressionSettings"]
for a in ar.get_assets_by_path("/Game/Characters/UEFN_Mannequin/Meshes", recursive=True): unreal.log("PY_MESH %s %s" % (a.asset_class_path.asset_name, a.package_name))
for s in support:
    unreal.log("PY_SUP %s -> %s" % (s, [str(d) for d in (ar.get_dependencies(s, opts) or []) if str(d).startswith("/Game")]))
