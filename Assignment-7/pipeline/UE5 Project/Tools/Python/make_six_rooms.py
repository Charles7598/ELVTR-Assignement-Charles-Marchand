"""The test level as 6 rooms of growing fights (designer, 2026-11-16) (the dummies: set_dummy_tpose.py).
  Room 1 (Guards room)  2 enemies          Room 4 (West room)   5 enemies + the Tank
  Room 2 (Hall)         3 enemies          Room 5 (new, north)  6 enemies + the Blademaster
  Room 3 (East room)    5 enemies          Room 6 (new, north)  6 enemies + the Tank + the Blademaster
Rooms 5 and 6 are new, north of the back corridor: a door in the middle of its north wall, a 9 m corridor, room 5
(40 x 30 m), a 10 m corridor, room 6 (50 x 35 m). The enemies of a room stand ~16 m from its door (aggro 20 m).
The Rogue is taken out of the East room (not in the designer's list). Extra Guards are removed.
Run headless (editor closed): powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script make_six_rooms.py
Safe to run twice: actors are found by label."""
import unreal

MAP = "/Game/DarkTouch/Maps/L_Graybox"
BP = "/Game/DarkTouch/Blueprints/"
GUARD = BP + "BP_DTEnemy_Guard.BP_DTEnemy_Guard_C"
TANK = BP + "BP_DTEnemy_Tank.BP_DTEnemy_Tank_C"
BLADE = BP + "BP_DTEnemy_Blademaster.BP_DTEnemy_Blademaster_C"
DUMMY_BP = BP + "BP_DTTrainingDummy"
CUBE = "/Game/LevelPrototyping/Meshes/SM_Cube"   # 100 cm, pivot on its minimum corner
FOLDER = "ArmyRooms"
WALL_H, T, FLOOR_T = 400.0, 100.0, 50.0
Z = {"Guard": 92.0, "Tank": 102.0, "Blade": 95.0}
FACE_SOUTH = -90.0

EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
R = unreal.DTRank
log = []

# (The dummies' look is set by set_dummy_tpose.py: the Guard's skin in a T-pose, designer 2026-11-16.)

# --- The level
unreal.EditorLoadingAndSavingUtils.load_map(MAP)
labels = {a.get_actor_label(): a for a in EAS.get_all_level_actors()}
cube = unreal.load_asset(CUBE)


def box(label, x, y, z, sx, sy, sz):
    """A box from SM_Cube: min corner (x, y, z), size (sx, sy, sz). Moved and resized if it exists."""
    actor = labels.get(label)
    if not actor:
        actor = EAS.spawn_actor_from_object(cube, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
        actor.set_actor_label(label)
        labels[label] = actor
    actor.modify()  # an existing actor sits in its own external package: without this its move is not saved
    actor.set_actor_location(unreal.Vector(x, y, z), False, False)
    actor.set_actor_scale3d(unreal.Vector(sx / 100.0, sy / 100.0, sz / 100.0))
    actor.set_folder_path(FOLDER)


def unit(label, cls_path, kind, x, y, rank):
    actor = labels.get(label)
    if not actor:
        actor = EAS.spawn_actor_from_class(unreal.load_class(None, cls_path), unreal.Vector(x, y, Z[kind]), unreal.Rotator(0, 0, FACE_SOUTH))
        actor.set_actor_label(label)
        labels[label] = actor
    actor.set_actor_location(unreal.Vector(x, y, Z[kind]), False, False)
    actor.set_actor_rotation(unreal.Rotator(0, 0, FACE_SOUTH), False)
    actor.set_editor_property("rank", rank)
    actor.set_folder_path(FOLDER if not label.startswith("Guard_") else "TestRooms")


def remove(label):
    if label in labels:
        EAS.destroy_actor(labels.pop(label))
        log.append("removed " + label)


# Rooms 5 and 6: the back corridor's north wall gets a door (x -200..200).
box("Army_Back_N", -5600, 15600, 0, 5400, T, WALL_H)
box("Army_Back_N_R", 200, 15600, 0, 5400, T, WALL_H)
FLOORS = {
    "Army_CorridorN1_Floor": (-200, 15700, 400, 1000),
    "Army_Room5_Floor": (-2000, 16700, 4000, 3000),
    "Army_CorridorN2_Floor": (-200, 19700, 400, 1100),
    "Army_Room6_Floor": (-2500, 20800, 5000, 3500),
}
WALLS = {
    "Army_CorridorN1_W": (-300, 15700, T, 900), "Army_CorridorN1_E": (200, 15700, T, 900),
    "Army_Room5_S_L": (-2100, 16600, 1900, T), "Army_Room5_S_R": (200, 16600, 1900, T),
    "Army_Room5_W": (-2100, 16700, T, 3000), "Army_Room5_E": (2000, 16700, T, 3000),
    "Army_Room5_N_L": (-2100, 19700, 1900, T), "Army_Room5_N_R": (200, 19700, 1900, T),
    "Army_CorridorN2_W": (-300, 19800, T, 900), "Army_CorridorN2_E": (200, 19800, T, 900),
    "Army_Room6_S_L": (-2600, 20700, 2400, T), "Army_Room6_S_R": (200, 20700, 2400, T),
    "Army_Room6_W": (-2600, 20800, T, 3500), "Army_Room6_E": (2500, 20800, T, 3500),
    "Army_Room6_N": (-2600, 24300, 5200, T),
}
for label, (x, y, sx, sy) in FLOORS.items():
    box(label, x, y, -FLOOR_T, sx, sy, FLOOR_T)
for label, (x, y, sx, sy) in WALLS.items():
    box(label, x, y, 0, sx, sy, WALL_H)
if "NavMeshBounds_NorthRooms" not in labels:
    nav = EAS.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0, 20000, 200), unreal.Rotator(0, 0, 0))
    nav.set_actor_label("NavMeshBounds_NorthRooms")
    labels["NavMeshBounds_NorthRooms"] = nav
# Default brush 200 cm: x -2700..2700, y 15500..24500.
labels["NavMeshBounds_NorthRooms"].set_actor_scale3d(unreal.Vector(27, 45, 4))
labels["NavMeshBounds_NorthRooms"].set_folder_path(FOLDER)

# Room 1 (Guards room): 2
for label in ("Guard_1", "Guard_2"):
    remove(label)
unit("Guard_3", GUARD, "Guard", -300, 8600, R.ASSET)
unit("Guard_4", GUARD, "Guard", 300, 8600, R.SHADOW)
# Room 2 (Hall): 3
for label in ("Army_Hall_Guard_4", "Army_Hall_Guard_5"):
    remove(label)
unit("Army_Hall_Guard_1", GUARD, "Guard", -600, 13400, R.SHADOW)
unit("Army_Hall_Guard_2", GUARD, "Guard", 0, 13600, R.SHADOW)
unit("Army_Hall_Guard_3", GUARD, "Guard", 600, 13400, R.ASSET)
# Room 3 (East): 5 (the Tank and the Blademaster move on to rooms 4 and 5; the Rogue leaves)
remove("Army East Rogue")
for i, (x, y, rank) in enumerate([(4000, 13600, R.SHADOW), (4500, 13600, R.SHADOW), (4000, 14200, R.ASSET),
                                   (4500, 14200, R.ASSET), (4250, 14700, R.ACE)], 1):
    unit("Army_East_Guard_%d" % i, GUARD, "Guard", x, y, rank)
# Room 4 (West): 5 + the Tank
for i, (x, y, rank) in enumerate([(-4000, 13600, R.SHADOW), (-4500, 13600, R.ASSET), (-4000, 14200, R.SHADOW),
                                   (-4500, 14200, R.ACE), (-4250, 14700, R.ASSET)], 1):
    unit("Army_West_Guard_%d" % i, GUARD, "Guard", x, y, rank)
unit("Army East Tank", TANK, "Tank", -3600, 13900, R.SHADOW)
labels["Army East Tank"].set_actor_label("Army_West_Tank")
labels["Army_West_Tank"] = labels.pop("Army East Tank")
# Room 5: 6 + the Blademaster
for i, (x, rank) in enumerate([(-1250, R.SHADOW), (-750, R.ASSET), (-250, R.SHADOW), (250, R.ASSET), (750, R.ACE), (1250, R.SHADOW)], 1):
    unit("Army_Room5_Guard_%d" % i, GUARD, "Guard", x, 18300, rank)
unit("Army East Blademaster", BLADE, "Blade", 0, 18900, R.SHADOW)
labels["Army East Blademaster"].set_actor_label("Army_Room5_Blademaster")
labels["Army_Room5_Blademaster"] = labels.pop("Army East Blademaster")
# Room 6: 6 + the Tank + the Blademaster
for i, (x, rank) in enumerate([(-1250, R.SHADOW), (-750, R.ASSET), (-250, R.ASSET), (250, R.ACE), (750, R.ACE), (1250, R.GENERAL)], 1):
    unit("Army_Room6_Guard_%d" % i, GUARD, "Guard", x, 22400, rank)
unit("Army_Room6_Tank", TANK, "Tank", -600, 23000, R.SHADOW)
unit("Army_Room6_Blademaster", BLADE, "Blade", 600, 23000, R.SHADOW)

# Count per room (by floor bounds), to check the result
rooms = {"1 Guards": (-1500, 7000, 1500, 10000), "2 Hall": (-2000, 11500, 2000, 15000), "3 East": (3000, 12000, 5500, 15000),
         "4 West": (-5500, 12000, -3000, 15000), "5 North": (-2000, 16700, 2000, 19700), "6 North": (-2500, 20800, 2500, 24300)}
for name, (x0, y0, x1, y1) in rooms.items():
    inside = [a.get_actor_label() for a in EAS.get_all_level_actors() if "DTEnemy" in a.get_class().get_name()
              and x0 <= a.get_actor_location().x <= x1 and y0 <= a.get_actor_location().y <= y1]
    log.append("room %s: %d %s" % (name, len(inside), sorted(inside)))
ok = unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
for line in log:
    unreal.log("PY_ROOMS " + line)
unreal.log("PY_DONE saved=%s" % ok)
