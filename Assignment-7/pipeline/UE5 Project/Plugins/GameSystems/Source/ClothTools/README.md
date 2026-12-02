# ClothTools (editor module)

Editor scripting for skeletal mesh cloth, callable from Python or an Editor Utility. No runtime code.

## UClothToolsLibrary
- `CreateClothFromSection(Mesh, LodIndex, SectionIndex, ClothName, CollisionAsset, MaxDistanceAtFullRed, OutError)`:
  creates clothing data from one mesh section (the same as "Create Clothing Data from Section" in the
  Skeletal Mesh editor), fills its **MaxDistance** mask from the section's vertex colour red channel, and binds
  the cloth to that section. Red 0 = the vertex stays on its skinned position, red 255 = it may move
  `MaxDistanceAtFullRed` cm away. Spheres and capsules of `CollisionAsset` become the cloth colliders.
- `MaxDistanceFromChannel(Channel, MaxDistanceAtFull)`: the conversion used above.

The mask is meant to be authored in a DCC: give the cloth its own material (so it is its own section) and bake
the max distance into the vertex colour red channel before exporting.

## Python
```python
import unreal
ok, err = unreal.ClothToolsLibrary.create_cloth_from_section(mesh, 0, 1, "Cloak", physics_asset, 40.0)
```

## Tests
`GameSystems.ClothTools.MaxDistanceFromVertexColor`.
