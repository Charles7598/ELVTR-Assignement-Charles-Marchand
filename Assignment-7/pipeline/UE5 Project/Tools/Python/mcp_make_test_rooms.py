# Two test rooms in L_Graybox (designer, 2026-11-08): one with only 4 training dummies, one with 4 Guards, joined by a
# 20 m corridor so the Guards (aggro 20 m) only notice the player at the end of it. The old room is left as it is.
# Run through the Unreal MCP ProgrammaticToolset with L_Graybox open, outside Play. Safe to run twice.
import json

SCENE = "editor_toolset.toolsets.scene.SceneTools."
ACTOR = "editor_toolset.toolsets.actor.ActorTools."
CUBE = "/Game/LevelPrototyping/Meshes/SM_Cube"  # 100 cm, pivot on its minimum corner
GUARD = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C"
NAV = "/Script/NavigationSystem.NavMeshBoundsVolume"
FOLDER = "TestRooms"

WALL_H = 400.0
WALL_T = 100.0
FLOOR_T = 50.0

# name: (min x, min y, size x, size y). Top of the floors at z = 0, like the old room.
FLOORS = {
    "Room_Dummy_Floor": (-1000, 3000, 2000, 2000),
    "Corridor_Floor": (-200, 5000, 400, 2000),
    "Room_Guards_Floor": (-1500, 7000, 3000, 3000),
}
WALLS = {
    "Room_Dummy_Wall_West": (-1100, 3000, WALL_T, 2000),
    "Room_Dummy_Wall_East": (1000, 3000, WALL_T, 2000),
    "Room_Dummy_Wall_South": (-1100, 2900, 2200, WALL_T),
    "Room_Dummy_Wall_North_L": (-1100, 5000, 900, WALL_T),
    "Room_Dummy_Wall_North_R": (200, 5000, 900, WALL_T),
    "Corridor_Wall_West": (-300, 5100, WALL_T, 1800),
    "Corridor_Wall_East": (200, 5100, WALL_T, 1800),
    "Room_Guards_Wall_South_L": (-1600, 6900, 1400, WALL_T),
    "Room_Guards_Wall_South_R": (200, 6900, 1400, WALL_T),
    "Room_Guards_Wall_West": (-1600, 7000, WALL_T, 3000),
    "Room_Guards_Wall_East": (1500, 7000, WALL_T, 3000),
    "Room_Guards_Wall_North": (-1600, 10000, 3200, WALL_T),
}
GUARD_SPOTS = {"Guard_1": (-700, 8600), "Guard_2": (-250, 8600), "Guard_3": (250, 8600), "Guard_4": (700, 8600)}  # all within 20 m of the door
DUMMY = "/Game/DarkTouch/Blueprints/BP_DTTrainingDummy.BP_DTTrainingDummy_C"
# A row with a free path down the middle to the corridor.
DUMMY_SPOTS = {"TrainingDummy": (-250, 4300), "TrainingDummy_2": (-750, 4300), "TrainingDummy_3": (250, 4300), "TrainingDummy_4": (750, 4300)}
START_SPOT = (0, 3400)
FACE_DOOR = -90.0
FACE_NORTH = 90.0


def call(tool, **kw):
    return execute_tool(tool, json.dumps(kw))["returnValue"]


def by_label():
    found = {}
    for actor in call(SCENE + "find_actors", name="", tag="", collision_channels=[]):
        found[call(ACTOR + "get_label", actor=actor)] = actor
    return found


def xform(x, y, z, yaw=0.0, scale=None):
    value = {"location": {"x": x, "y": y, "z": z}, "rotation": {"pitch": 0, "yaw": yaw, "roll": 0}}
    value["scale"] = scale if scale else {"x": 1, "y": 1, "z": 1}
    return value


def cube(existing, label, x, y, z, sx, sy, sz):
    if label in existing:
        return None
    return call(SCENE + "add_to_scene_from_asset", asset_path=CUBE, name=label, snap_to_ground=False,
                xform=xform(x, y, z, 0.0, {"x": sx / 100.0, "y": sy / 100.0, "z": sz / 100.0}))


def place(actor, x, y, yaw):
    current = call(ACTOR + "get_actor_transform", actor=actor, worldspace=True)
    call(ACTOR + "set_actor_transform", actor=actor, worldspace=True,
         xform=xform(x, y, current["location"]["z"], yaw, current["scale"]))


def run():
    existing = by_label()
    new = []
    for label, (x, y, sx, sy) in FLOORS.items():
        new.append(cube(existing, label, x, y, -FLOOR_T, sx, sy, FLOOR_T))
    for label, (x, y, sx, sy) in WALLS.items():
        new.append(cube(existing, label, x, y, 0.0, sx, sy, WALL_H))
    if "NavMeshBounds_TestRooms" not in existing:
        # Default brush is 200 cm: covers both rooms and the corridor.
        new.append(call(SCENE + "add_to_scene_from_class", actor_type={"refPath": NAV}, name="NavMeshBounds_TestRooms",
                        snap_to_ground=False, xform=xform(0.0, 6500.0, 200.0, 0.0, {"x": 17, "y": 37, "z": 4})))
    if "Guard_4" not in existing:
        guard_z = call(ACTOR + "get_actor_transform", actor=existing["Guard_1"], worldspace=True)["location"]["z"]
        new.append(call(SCENE + "add_to_scene_from_class", actor_type={"refPath": GUARD}, name="Guard_4", snap_to_ground=False,
                        xform=xform(GUARD_SPOTS["Guard_4"][0], GUARD_SPOTS["Guard_4"][1], guard_z, FACE_DOOR)))
    dummy_z = call(ACTOR + "get_actor_transform", actor=existing["TrainingDummy"], worldspace=True)["location"]["z"]
    for label, (x, y) in DUMMY_SPOTS.items():
        if label not in existing:
            new.append(call(SCENE + "add_to_scene_from_class", actor_type={"refPath": DUMMY}, name=label, snap_to_ground=False,
                            xform=xform(x, y, dummy_z, FACE_DOOR)))

    labels = by_label()
    for label, (x, y) in GUARD_SPOTS.items():
        place(labels[label], x, y, FACE_DOOR)
    for label, (x, y) in DUMMY_SPOTS.items():
        place(labels[label], x, y, FACE_DOOR)
    place(labels["PlayerStart"], START_SPOT[0], START_SPOT[1], FACE_NORTH)

    names = list(FLOORS) + list(WALLS) + ["NavMeshBounds_TestRooms"] + list(GUARD_SPOTS) + list(DUMMY_SPOTS) + ["PlayerStart"]
    for label in names:
        if label != "PlayerStart":
            call(SCENE + "set_actor_folder", actor=labels[label], folder_path=FOLDER)
    # Empty list = every dirty package, the only way to write actors that are not on disk yet (one file per actor).
    saved = call("editor_toolset.toolsets.asset.AssetTools.save_assets", asset_paths=[])
    report = {label: call(ACTOR + "get_actor_bounds", actor=labels[label]) for label in ("Room_Guards_Floor", "Guard_4", "PlayerStart", "NavMeshBounds_TestRooms")}
    return {"created": len([n for n in new if n]), "saved": saved, "report": report}
