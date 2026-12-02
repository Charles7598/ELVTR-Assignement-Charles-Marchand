# Three more rooms in L_Graybox to test Raise, Reap and the army in full (designer, 2026-11-11), north of the Guards
# room, joined in a loop:
#   Guards room --north door--> corridor B --> HALL (5 Guards, every rank)
#   HALL --east door--> corridor E --> EAST room (4 Guards)      HALL --west door--> corridor W --> WEST room (4 Guards)
#   HALL, EAST and WEST rooms --north doors--> BACK corridor running behind the three (the loop).
# The Guards of a room stand ~20 m (their aggro) from its doors: they notice the player as it comes in.
# The Guards room's north wall becomes its left half (moved and scaled, not deleted) and gets a right half: a door.
# Run through the Unreal MCP ProgrammaticToolset with L_Graybox open, outside Play. Safe to run twice.
import json

SCENE = "editor_toolset.toolsets.scene.SceneTools."
ACTOR = "editor_toolset.toolsets.actor.ActorTools."
OBJECT = "editor_toolset.toolsets.object.ObjectTools."
CUBE = "/Game/LevelPrototyping/Meshes/SM_Cube"  # 100 cm, pivot on its minimum corner
GUARD = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C"
NAV = "/Script/NavigationSystem.NavMeshBoundsVolume"
FOLDER = "ArmyRooms"
WALL_H = 400.0
T = 100.0          # wall thickness
FLOOR_T = 50.0

# name: (min x, min y, size x, size y). Floors' top at z = 0.
FLOORS = {
    "Army_CorridorB_Floor": (-200, 10000, 400, 1500),
    "Army_Hall_Floor": (-2000, 11500, 4000, 3500),
    "Army_CorridorE_Floor": (2000, 13000, 1000, 400),
    "Army_East_Floor": (3000, 12000, 2500, 3000),
    "Army_CorridorW_Floor": (-3000, 13000, 1000, 400),
    "Army_West_Floor": (-5500, 12000, 2500, 3000),
    "Army_Back_Floor": (-5500, 15000, 11000, 600),
}
WALLS = {
    # The Guards room's north wall, now with a door in the middle (its existing wall becomes the left half).
    "Room_Guards_Wall_North": (-1600, 10000, 1400, T),
    "Army_GuardsNorth_R": (200, 10000, 1400, T),
    # Corridor B
    "Army_CorridorB_W": (-300, 10100, T, 1400),
    "Army_CorridorB_E": (200, 10100, T, 1400),
    # Hall: south (door x -200..200), east and west (door y 13000..13400), north (door x -200..200)
    "Army_Hall_S_L": (-2100, 11400, 1900, T),
    "Army_Hall_S_R": (200, 11400, 1900, T),
    "Army_Hall_E_S": (2000, 11500, T, 1500),
    "Army_Hall_E_N": (2000, 13400, T, 1600),
    "Army_Hall_W_S": (-2100, 11500, T, 1500),
    "Army_Hall_W_N": (-2100, 13400, T, 1600),
    "Army_Hall_N_L": (-2100, 15000, 1900, T),
    "Army_Hall_N_R": (200, 15000, 1900, T),
    # Corridors E and W
    "Army_CorridorE_S": (2100, 12900, 900, T),
    "Army_CorridorE_N": (2100, 13400, 900, T),
    "Army_CorridorW_S": (-3000, 12900, 900, T),
    "Army_CorridorW_N": (-3000, 13400, 900, T),
    # East room: west wall with the corridor door, east, south, north (door x 4050..4450)
    "Army_East_W_S": (2900, 12000, T, 1000),
    "Army_East_W_N": (2900, 13400, T, 1600),
    "Army_East_E": (5500, 11900, T, 3200),
    "Army_East_S": (2900, 11900, 2700, T),
    "Army_East_N_L": (2900, 15000, 1150, T),
    "Army_East_N_R": (4450, 15000, 1150, T),
    # West room, mirrored (north door x -4450..-4050)
    "Army_West_E_S": (-3000, 12000, T, 1000),
    "Army_West_E_N": (-3000, 13400, T, 1600),
    "Army_West_W": (-5600, 11900, T, 3200),
    "Army_West_S": (-5600, 11900, 2700, T),
    "Army_West_N_L": (-5600, 15000, 1150, T),
    "Army_West_N_R": (-4050, 15000, 1150, T),
    # Back corridor behind the three rooms (its south side is their north walls, plus the gaps over corridors E/W)
    "Army_Back_N": (-5600, 15600, 11200, T),
    "Army_Back_Gap_E": (2100, 15000, 800, T),
    "Army_Back_Gap_W": (-2900, 15000, 800, T),
}
# label: (x, y, rank). Hall: every rank; side rooms: smaller fights.
GUARDS = {
    "Army_Hall_Guard_1": (-900, 13400, "Shadow"),
    "Army_Hall_Guard_2": (-300, 13600, "Shadow"),
    "Army_Hall_Guard_3": (300, 13600, "Asset"),
    "Army_Hall_Guard_4": (900, 13400, "Ace"),
    "Army_Hall_Guard_5": (0, 14300, "General"),
    "Army_East_Guard_1": (4000, 13600, "Shadow"),
    "Army_East_Guard_2": (4500, 13600, "Shadow"),
    "Army_East_Guard_3": (4000, 14200, "Asset"),
    "Army_East_Guard_4": (4500, 14200, "Asset"),
    "Army_West_Guard_1": (-4000, 13600, "Shadow"),
    "Army_West_Guard_2": (-4500, 13600, "Asset"),
    "Army_West_Guard_3": (-4000, 14200, "Shadow"),
    "Army_West_Guard_4": (-4500, 14200, "Ace"),
}
FACE_SOUTH = -90.0


def call(tool, **kw):
    return execute_tool(tool, json.dumps(kw))["returnValue"]


def by_label():
    found = {}
    for actor in call(SCENE + "find_actors", name="", tag="", collision_channels=[]):
        found[call(ACTOR + "get_label", actor=actor)] = actor
    return found


def xform(x, y, z, yaw=0.0, scale=None):
    return {"location": {"x": x, "y": y, "z": z}, "rotation": {"pitch": 0, "yaw": yaw, "roll": 0},
            "scale": scale if scale else {"x": 1, "y": 1, "z": 1}}


def box(existing, label, x, y, z, sx, sy, sz):
    scale = {"x": sx / 100.0, "y": sy / 100.0, "z": sz / 100.0}
    if label in existing:
        # Existing box (the Guards room's north wall): moved and resized in place.
        call(ACTOR + "set_actor_transform", actor=existing[label], worldspace=True, xform=xform(x, y, z, 0.0, scale))
        return None
    return call(SCENE + "add_to_scene_from_asset", asset_path=CUBE, name=label, snap_to_ground=False, xform=xform(x, y, z, 0.0, scale))


def run():
    existing = by_label()
    log = []
    for label, (x, y, sx, sy) in FLOORS.items():
        box(existing, label, x, y, -FLOOR_T, sx, sy, FLOOR_T)
    for label, (x, y, sx, sy) in WALLS.items():
        box(existing, label, x, y, 0.0, sx, sy, WALL_H)
    if "NavMeshBounds_ArmyRooms" not in existing:
        # Default brush 200 cm: x -5700..5700, y 9800..15700.
        call(SCENE + "add_to_scene_from_class", actor_type={"refPath": NAV}, name="NavMeshBounds_ArmyRooms",
             snap_to_ground=False, xform=xform(0.0, 12750.0, 200.0, 0.0, {"x": 57, "y": 29.5, "z": 4}))
    guard_z = call(ACTOR + "get_actor_transform", actor=existing["Guard_1"], worldspace=True)["location"]["z"]
    for label, (x, y, rank) in GUARDS.items():
        if label not in existing:
            call(SCENE + "add_to_scene_from_class", actor_type={"refPath": GUARD}, name=label, snap_to_ground=False,
                 xform=xform(x, y, guard_z, FACE_SOUTH))
    labels = by_label()
    for label, (x, y, rank) in GUARDS.items():
        ok = call(OBJECT + "set_properties", instance=labels[label], values=json.dumps({"Rank": rank}))
        log.append("%s %s %s" % (label, rank, "ok" if ok else "FAIL"))
    for label in list(FLOORS) + list(WALLS) + list(GUARDS) + ["NavMeshBounds_ArmyRooms"]:
        if label != "Room_Guards_Wall_North" and label in labels:
            call(SCENE + "set_actor_folder", actor=labels[label], folder_path=FOLDER)
    saved = call("editor_toolset.toolsets.asset.AssetTools.save_assets", asset_paths=[])
    missing = [l for l in list(FLOORS) + list(WALLS) + list(GUARDS) + ["NavMeshBounds_ArmyRooms"] if l not in labels]
    return {"log": log, "missing": missing, "saved": saved,
            "hall": call(ACTOR + "get_actor_bounds", actor=labels["Army_Hall_Floor"]),
            "rank_check": str(call(OBJECT + "get_properties", instance=labels["Army_Hall_Guard_5"], properties=["Rank", "UnitName"]))[:200]}
