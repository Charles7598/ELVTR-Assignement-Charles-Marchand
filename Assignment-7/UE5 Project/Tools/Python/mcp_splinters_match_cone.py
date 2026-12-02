# Splinters: the shards cover exactly the cone that deals the damage (designer 2026-11-10). Re-runnable.
# Run through the Unreal MCP ProgrammaticToolset (execute_tool_script), editor open.
# The Niagara system reads the user parameters sent by UDTSpellEffect_Cone: Length (cm), Angle (full opening, deg),
# BaseHalfWidth (cm, the area that hits), StartHalfWidth (cm, the spot the shards are born on) and ApexOffset (local
# vector, cm: the point behind that spot where the shards' paths meet).
# - Each shard is born on a small spot at the torso (StartHalfWidth, W2-GP-31: almost one point, more readable; the area
#   that hits keeps its wide base) and flies away from the point behind it (AddVelocityFromPoint), at the cone's angle, so
#   the leftmost shard goes left and the rightmost right (W2-GP-30). The old random cone (AddVelocity) is disabled.
# - With a lifetime of exactly 1 s and no drag, the fastest shard (speed = Length cm/s) stops at the far end.
# - ScaleVelocity squashes the height only, in World space (W2-GP-29: in Local space it bent the shards sideways).
#   It must run after the velocity module, so it is re-added at the end of the spawn stack when needed.
import json
import re

N = "NiagaraToolsets.NiagaraToolset_System."
SYSTEM = "/Game/DarkTouch/VFX/Combat/NS_Splinters.NS_Splinters"
EMITTERS = ["OmnidirectionalBurst", "Ribbon_Trail_Leader"]
FLOAT = {"classStructOrEnum": {"refPath": "/Script/Niagara.NiagaraFloat"}}
VEC3 = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.Vector3f"}}
USER = {"Length": 4000.0, "Angle": 30.0, "BaseHalfWidth": 68.0, "StartHalfWidth": 10.0, "Empowered": 0.0}  # Defaults: the canon cone.
APEX_DEFAULT = -37.32  # 10 / tan(15 deg): the code sends the real value on every cast.
LIFETIME = 1.0
NEAREST_SPEED = 400.0  # cm/s: the slowest shards fill the start of the cone.
GRAVITY = -100.0
FLATTEN = 0.15  # The area that hits is a flat wedge (4 m high at most): squash the height.
SCALE_VELOCITY = "/Niagara/Modules/Spawn/Velocity/ScaleVelocity.ScaleVelocity"
FROM_POINT = "/Niagara/Modules/Spawn/Velocity/AddVelocityFromPoint.AddVelocityFromPoint"
RANDOM_RANGE = "/Niagara/DynamicInputs/UniformRange/V2/RandomRangeFloat.RandomRangeFloat"


def call(tool, **kw):
    return execute_tool(N + tool, json.dumps(kw))


def f(v):
    return {"struct": {"refPath": "/Script/Niagara.NiagaraFloat"}, "value": {"value": v}}


def vec(x, y, z):
    return {"struct": {"refPath": "/Script/CoreUObject.Vector3f"}, "value": {"x": x, "y": y, "z": z}}


def space(name):
    return {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"},
            "value": {"enum": {"refPath": "/Script/Niagara.ENiagaraCoordinateSpace"},
                      "enumName": "ENiagaraCoordinateSpace::" + name, "displayName": name}}


def linked(name, type_=FLOAT):
    return {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked"},
            "value": {"linkedVariable": {"name": "User." + name, "type": type_}}}


def dynamic(asset):
    return {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_DynamicInput"},
            "value": {"dynamicInputAsset": {"refPath": asset}}}


def ref(emitter, script, module, stack):
    return {"system": {"refPath": SYSTEM}, "emitterName": emitter, "scriptName": script, "moduleName": module,
            "rendererIndex": -1, "inputNameStack": stack}


def set_input(emitter, script, module, stack, data, log):
    try:
        call("SetStackInputData", stackInputRef=ref(emitter, script, module, stack), inputData=data)
        log.append("ok " + emitter + "." + module + "." + "/".join(stack))
    except Exception as e:
        log.append("FAIL " + emitter + "." + module + "." + "/".join(stack) + ": " + str(e)[:200])


def spawn_modules(emitter):
    topo = str(call("GetEmitterTopology", emitterRef=ref(emitter, "", "", [])))
    i = topo.find("ParticleSpawnScript")
    j = topo.find("ParticleUpdateScript", i)
    return re.findall(r"'moduleName': '([^']+)'", topo[i:j])


def add(emitter, asset, log):
    try:
        call("AddModule", moduleLocationRef=ref(emitter, "ParticleSpawnScript", "", []), moduleAsset={"refPath": asset})
        log.append("added " + asset.split(".")[-1] + " on " + emitter)
    except Exception as e:
        log.append("FAIL add " + asset + " on " + emitter + ": " + str(e)[:200])


def run():
    log = []
    try:
        variables = [{"name": name, "type": FLOAT, "defaultValue": f(value), "description": ""} for name, value in USER.items()]
        variables.append({"name": "ApexOffset", "type": VEC3, "defaultValue": vec(APEX_DEFAULT, 0.0, 0.0), "description": ""})
        call("AddUserVariables", system={"refPath": SYSTEM}, variablesToAdd=variables)
        log.append("ok user variables")
    except Exception as e:
        log.append("FAIL user variables: " + str(e)[:300])
    for em in EMITTERS:
        set_input(em, "ParticleSpawnScript", "InitializeParticle", ["Lifetime Min"], f(LIFETIME), log)
        set_input(em, "ParticleSpawnScript", "InitializeParticle", ["Lifetime Max"], f(LIFETIME), log)
        set_input(em, "ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], linked("StartHalfWidth"), log)
        set_input(em, "ParticleUpdateScript", "Drag", ["Drag"], f(0.0), log)
        set_input(em, "ParticleUpdateScript", "GravityForce", ["Gravity"], vec(0.0, 0.0, GRAVITY), log)

        modules = spawn_modules(em)
        if "AddVelocity" in modules:
            try:
                call("SetModuleEnabled", moduleRef=ref(em, "ParticleSpawnScript", "AddVelocity", []), bEnabled=False)
                log.append("disabled AddVelocity on " + em)
            except Exception as e:
                log.append("FAIL disable AddVelocity on " + em + ": " + str(e)[:200])
        if "AddVelocityFromPoint" not in modules:
            add(em, FROM_POINT, log)
        modules = spawn_modules(em)
        if "ScaleVelocity" in modules and modules.index("ScaleVelocity") < modules.index("AddVelocityFromPoint"):
            call("RemoveModule", moduleToRemove=ref(em, "ParticleSpawnScript", "ScaleVelocity", []))
            log.append("removed ScaleVelocity (before the velocity) on " + em)
            modules = spawn_modules(em)
        if "ScaleVelocity" not in modules:
            add(em, SCALE_VELOCITY, log)
        log.append(em + " spawn stack: " + ", ".join(spawn_modules(em)))

        set_input(em, "ParticleSpawnScript", "AddVelocityFromPoint", ["Origin Offset"], linked("ApexOffset", VEC3), log)
        set_input(em, "ParticleSpawnScript", "AddVelocityFromPoint", ["Origin Offset Coordinate Space"], space("Local"), log)
        set_input(em, "ParticleSpawnScript", "AddVelocityFromPoint", ["Velocity Strength"], dynamic(RANDOM_RANGE), log)
        set_input(em, "ParticleSpawnScript", "AddVelocityFromPoint", ["Velocity Strength", "Minimum"], f(NEAREST_SPEED), log)
        set_input(em, "ParticleSpawnScript", "AddVelocityFromPoint", ["Velocity Strength", "Maximum"], linked("Length"), log)
        set_input(em, "ParticleSpawnScript", "ScaleVelocity", ["Scale Added Velocity"], vec(1.0, 1.0, FLATTEN), log)
        set_input(em, "ParticleSpawnScript", "ScaleVelocity", ["Coordinate Space"], space("World"), log)
    users = call("GetUserVariables", system={"refPath": SYSTEM})
    issues = call("GetSystemCompileState", system={"refPath": SYSTEM})
    execute_tool("editor_toolset.toolsets.asset.AssetTools.save_assets", json.dumps({"asset_paths": ["/Game/DarkTouch/VFX/Combat/NS_Splinters"]}))
    return {"log": log, "users": re.findall(r"'name': '(User\.[^']+)'", str(users)), "compile": str(issues)[:700]}


result = run()
