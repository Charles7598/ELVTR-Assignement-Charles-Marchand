"""Lists the cloth-related Python API of this engine (editor tooling only)."""
import unreal
names = [n for n in dir(unreal) if "loth" in n]
unreal.log("PY_ CLOTH_TYPES " + ", ".join(names))
for t in ("ClothingAssetCommon", "ClothLODDataCommon", "ClothPhysicalMeshData", "ClothingAssetFactory", "SkeletalMeshEditorSubsystem", "ChaosClothAsset", "ClothingAssetBase"):
    c = getattr(unreal, t, None)
    if c:
        unreal.log("PY_ %s: %s" % (t, ", ".join(m for m in dir(c) if not m.startswith("_"))[:3000]))
