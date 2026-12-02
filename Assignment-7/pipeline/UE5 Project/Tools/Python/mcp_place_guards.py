# Combat block v1 (W2-GP-01): 3 Guards in L_Graybox and a navigation mesh over the room.
# Run through the Unreal MCP ProgrammaticToolset with L_Graybox open. Re-runnable: existing Guards and nav volume are kept.
import json

GUARD = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C"
NAV = "/Script/NavigationSystem.NavMeshBoundsVolume"
SPOTS = [("Guard_1", 1750.0, 450.0), ("Guard_2", 1850.0, -350.0), ("Guard_3", 1650.0, -950.0)]


def find(name):
    return execute_tool("editor_toolset.toolsets.scene.SceneTools.find_actors",
                        json.dumps({"name": name, "tag": "", "collision_channels": []}))["returnValue"]


def add(cls, name, x, y, z, yaw=180.0, scale=None, snap=True):
    xform = {"location": {"x": x, "y": y, "z": z}, "rotation": {"pitch": 0, "yaw": yaw, "roll": 0}}
    if scale:
        xform["scale"] = scale
    return execute_tool("editor_toolset.toolsets.scene.SceneTools.add_to_scene_from_class",
                        json.dumps({"actor_type": {"refPath": cls}, "name": name, "xform": xform, "snap_to_ground": snap}))


def run():
    made = []
    for name, x, y in SPOTS:
        if not find(name):
            add(GUARD, name, x, y, 100.0)
            made.append(name)
    if not find("NavMeshBounds_Graybox"):
        # Default brush is 200 cm: scale 22 x 22 x 4 covers the 44 m room and its steps.
        add(NAV, "NavMeshBounds_Graybox", 0.0, 0.0, 200.0, yaw=0.0, scale={"x": 22, "y": 22, "z": 4}, snap=False)
        made.append("NavMeshBounds_Graybox")
    return {"made": made, "guards": [find(n) for n, _, _ in SPOTS]}
