# Combat block v1 VFX (W2-GP-01), first candidate: NS_RawNova (a wide burst on the ground) and NS_Splinters
# (a forward cone of shards), both made from a copy of NS_Deathbolt_Impact (same colours as the Deathbolt).
# Run through the Unreal MCP ProgrammaticToolset. Re-runnable.
import json

V = "/Game/DarkTouch/VFX/Combat/"
SRC = "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Impact"
BURST = "OmnidirectionalBurst"
LEADERS = "Ribbon_Trail_Leader"


def exists(p):
    return execute_tool("editor_toolset.toolsets.asset.AssetTools.exists", json.dumps({"path": p}))["returnValue"]


def f(v):
    return {"struct": {"refPath": "/Script/Niagara.NiagaraFloat"}, "value": {"value": v}}


def i(v):
    return {"struct": {"refPath": "/Script/Niagara.NiagaraInt32"}, "value": {"value": v}}


def vec(x, y, z):
    return {"struct": {"refPath": "/Script/CoreUObject.Vector3f"}, "value": {"x": x, "y": y, "z": z}}


def enum(enum_path, enum_name):
    return {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"},
            "value": {"enum": {"refPath": enum_path}, "enumName": enum_name}}


def set_input(system, emitter, script, module, stack, data, log):
    ref = {"system": {"refPath": system}, "emitterName": emitter, "scriptName": script, "moduleName": module,
           "rendererIndex": -1, "inputNameStack": stack}
    try:
        execute_tool("NiagaraToolsets.NiagaraToolset_System.SetStackInputData", json.dumps({"stackInputRef": ref, "inputData": data}))
        log.append("ok " + emitter + "." + module + "." + "/".join(stack))
    except Exception as e:
        log.append("FAIL " + emitter + "." + module + "." + "/".join(stack) + ": " + str(e)[:160])


def run():
    log = []
    for name in ["NS_RawNova", "NS_Splinters"]:
        if not exists(V + name):
            execute_tool("editor_toolset.toolsets.asset.AssetTools.duplicate", json.dumps({"path": SRC, "new_path": V + name}))

    nova = V + "NS_RawNova.NS_RawNova"
    # A 6 m circle: many embers spread over a wide flat sphere, thrown outward from the centre.
    set_input(nova, BURST, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], i(450), log)
    set_input(nova, BURST, "ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], f(520.0), log)
    set_input(nova, BURST, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], f(150.0), log)
    set_input(nova, BURST, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], f(600.0), log)
    set_input(nova, LEADERS, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], i(28), log)
    set_input(nova, LEADERS, "ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], f(300.0), log)
    set_input(nova, LEADERS, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], f(400.0), log)
    set_input(nova, LEADERS, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], f(900.0), log)

    spl = V + "NS_Splinters.NS_Splinters"
    # Shards thrown forward (+X of the system = the aim) in a 30 degree cone, fast, little gravity.
    mode = "/Niagara/Enums/Utility/ENiagara_VelocityMode.ENiagara_VelocityMode"
    for em in [BURST, LEADERS]:
        set_input(spl, em, "ParticleSpawnScript", "AddVelocity", ["Velocity Mode"], enum(mode, "ENiagara_VelocityMode::NewEnumerator2"), log)
        set_input(spl, em, "ParticleSpawnScript", "AddVelocity", ["Cone Axis"], vec(1.0, 0.0, 0.0), log)
        set_input(spl, em, "ParticleSpawnScript", "AddVelocity", ["Cone Angle"], f(15.0), log)
        set_input(spl, em, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], f(1800.0), log)
        set_input(spl, em, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], f(3600.0), log)
        set_input(spl, em, "ParticleUpdateScript", "GravityForce", ["Gravity"], vec(0.0, 0.0, -200.0), log)
    set_input(spl, BURST, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], i(160), log)
    set_input(spl, LEADERS, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], i(18), log)

    execute_tool("editor_toolset.toolsets.asset.AssetTools.save_assets", json.dumps({"asset_paths": [V + "NS_RawNova", V + "NS_Splinters"]}))
    return {"log": log}
