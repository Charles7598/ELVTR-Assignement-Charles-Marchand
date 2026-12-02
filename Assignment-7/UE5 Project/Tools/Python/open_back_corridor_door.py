"""Opens the door in the back corridor's north wall (x -200..200), toward corridor N1 and room 5 (designer,
2026-11-17: the wall was still whole). make_six_rooms.py meant to shorten Army_Back_N to its left half, but the
level kept it 11 200 cm long over the door. Safe to run twice.
usage: run_ue_python.ps1 -Script <full path>\open_back_corridor_door.py   (editor closed)"""
import unreal

EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
unreal.EditorLoadingAndSavingUtils.load_map("/Game/DarkTouch/Maps/L_Graybox")
walls = [a for a in EAS.get_all_level_actors() if a.get_actor_label() == "Army_Back_N"]
if len(walls) != 1:
    raise RuntimeError("PY_FAIL expected 1 Army_Back_N, found %d" % len(walls))
wall = walls[0]
# The actor lives in its own external package: modify() marks it dirty so the save writes it (without it the move
# was never saved, which is why make_six_rooms.py left the wall whole).
wall.modify()
# SM_Cube: 100 cm, pivot on its minimum corner. Left half: x -5600..-200.
wall.set_actor_location(unreal.Vector(-5600, 15600, 0), False, False)
wall.set_actor_scale3d(unreal.Vector(54.0, 1.0, 4.0))
# Check: nothing solid stands in the door any more.
blocking = []
for a in EAS.get_all_level_actors():
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    o, e = a.get_actor_bounds(False)
    if e.x > 100000:
        continue
    if o.x - e.x < 200 and o.x + e.x > -200 and o.y - e.y < 15700 and o.y + e.y > 15600 and o.z + e.z > 10:
        blocking.append(a.get_actor_label())
if blocking:
    raise RuntimeError("PY_FAIL the door is still blocked by %s" % blocking)
ok = unreal.EditorLoadingAndSavingUtils.save_packages([wall.get_package()], False)
o, e = wall.get_actor_bounds(False)
unreal.log("PY_DONE Army_Back_N x %.0f..%.0f, door open, saved=%s" % (o.x - e.x, o.x + e.x, ok))
