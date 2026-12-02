"""Combat block v1 (W2-GP-01): 3 Guards in L_Graybox and a nav mesh volume over the room. Editor tooling only.
Run headless: powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script place_guards.py
Re-runnable: actors with the same label are kept, not duplicated."""
import unreal

MAP = "/Game/DarkTouch/Maps/L_Graybox"
GUARD = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C"
# Far side of the room, facing the player start (yaw 180). Floor top at z 0; capsule half height 88.
SPOTS = [("Guard_1", 1750.0, 450.0), ("Guard_2", 1850.0, -350.0), ("Guard_3", 1650.0, -950.0)]

ELL = unreal.EditorLevelLibrary
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

unreal.EditorLoadingAndSavingUtils.load_map(MAP)
labels = {a.get_actor_label(): a for a in EAS.get_all_level_actors()}

guard_class = unreal.load_class(None, GUARD)
if not guard_class:
    raise RuntimeError("PY_FAIL no Guard class " + GUARD)

made = []
for label, x, y in SPOTS:
    if label in labels:
        continue
    actor = EAS.spawn_actor_from_class(guard_class, unreal.Vector(x, y, 92.0), unreal.Rotator(0.0, 0.0, 180.0))
    actor.set_actor_label(label)
    made.append(label)

if "NavMeshBounds_Graybox" not in labels:
    nav = EAS.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0.0, 0.0, 200.0), unreal.Rotator(0.0, 0.0, 0.0))
    nav.set_actor_label("NavMeshBounds_Graybox")
    # Default brush is 200 cm: 22 x 22 x 4 covers the 44 m room and its steps.
    nav.set_actor_scale3d(unreal.Vector(22.0, 22.0, 4.0))
    made.append("NavMeshBounds_Graybox")

# World Partition maps do not auto-create the nav data actor: without it the Guards find no RecastNavMesh and fall back
# to walking straight at the player (they get stuck on the steps). RuntimeGeneration=Dynamic (DefaultEngine.ini) builds
# the tiles at play time, so the actor is enough.
# The nav system creates "RecastNavMesh-Default" by itself when the map loads, but never saves it: it is relabelled
# (which marks its external actor package dirty) so the save below writes it.
navmeshes = [a for a in EAS.get_all_level_actors() if isinstance(a, unreal.RecastNavMesh)]
if not navmeshes:
    navmeshes = [EAS.spawn_actor_from_class(unreal.RecastNavMesh, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))]
if navmeshes[0].get_actor_label() != "RecastNavMesh_Graybox":
    navmeshes[0].modify()
    navmeshes[0].set_actor_label("RecastNavMesh_Graybox")
    made.append("RecastNavMesh_Graybox")

ok = unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("PY_DONE placed %s, saved=%s" % (made, ok))
