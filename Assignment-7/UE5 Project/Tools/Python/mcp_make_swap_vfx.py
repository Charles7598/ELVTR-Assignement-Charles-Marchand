# Swap VFX, first candidate (designer's concept, 2026-11-13). Run through the Unreal MCP ProgrammaticToolset
# (execute_tool_script), editor open, after make_swap_assets.py made the three copies in /Game/DarkTouch/VFX/Swap.
# Re-runnable: every value is set from the source system's value or written as is, never multiplied twice.
# - NS_SwapSmoke (copy of NS_CorpseMist): the same tongues of mist born on the body, SMOKE_RATE times denser and
#   SMOKE_SIZE times bigger, so the body disappears in it. Its colours (dark smoke, cyan edges) come from
#   DA_SpellEffect_Swap (SmokeColors / SmokeFloats), sent by ADTSwapSequence.
# - NS_SwapFlash (copy of NS_Deathbolt_Impact): the flash where the two streaks cross, as is.
# - NS_SwapArrival (copy of NS_RawNova): a small ring of sparks and smoke at the arrival point (RING_RADIUS).
import json

N = "NiagaraToolsets.NiagaraToolset_System."
V = "/Game/DarkTouch/VFX/Swap/"
SOURCE_MIST = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist.NS_CorpseMist"
SMOKE = V + "NS_SwapSmoke.NS_SwapSmoke"
ARRIVAL = V + "NS_SwapArrival.NS_SwapArrival"
SMOKE_RATE = 6.0
SMOKE_SIZE = 2.0
RING_RADIUS = 110.0
FLOAT = "/Script/Niagara.NiagaraFloat"
INT = "/Script/Niagara.NiagaraInt32"


def call(tool, **kw):
    return execute_tool(N + tool, json.dumps(kw))["returnValue"]


def ref(system, em, script, module, stack=None):
    return {"system": {"refPath": system}, "emitterName": em, "scriptName": script, "moduleName": module,
            "rendererIndex": -1, "inputNameStack": stack or []}


def read_float(system, em, script, module, name):
    for i in call("GetModuleInputValues", moduleRef=ref(system, em, script, module))["inputs"]:
        if i["name"] == name:
            return float(i["value"]["value"]["value"])
    raise RuntimeError("no input %s in %s.%s" % (name, em, module))


def set_value(system, em, script, module, stack, struct, value, log):
    try:
        call("SetStackInputData", stackInputRef=ref(system, em, script, module, stack),
             inputData={"struct": {"refPath": struct}, "value": {"value": value}})
        log.append("ok %s.%s.%s = %s" % (em, module, "/".join(stack), value))
    except Exception as e:
        log.append("FAIL %s.%s.%s: %s" % (em, module, "/".join(stack), str(e)[:160]))


def run():
    log = []
    for em in ("Mist", "EdgeMist"):
        for script, module, name, factor in (("EmitterUpdateScript", "SpawnRate", "SpawnRate", SMOKE_RATE),
                                             ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Min", SMOKE_SIZE),
                                             ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Max", SMOKE_SIZE)):
            base = read_float(SOURCE_MIST, em, script, module, name)
            set_value(SMOKE, em, script, module, [name], FLOAT, base * factor, log)

    burst, leaders = "OmnidirectionalBurst", "Ribbon_Trail_Leader"
    set_value(ARRIVAL, burst, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], INT, 140, log)
    set_value(ARRIVAL, burst, "ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], FLOAT, RING_RADIUS, log)
    set_value(ARRIVAL, burst, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], FLOAT, 120.0, log)
    set_value(ARRIVAL, burst, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], FLOAT, 380.0, log)
    set_value(ARRIVAL, leaders, "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], INT, 12, log)
    set_value(ARRIVAL, leaders, "ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], FLOAT, RING_RADIUS * 0.7, log)
    set_value(ARRIVAL, leaders, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], FLOAT, 250.0, log)
    set_value(ARRIVAL, leaders, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], FLOAT, 550.0, log)

    saved = execute_tool("editor_toolset.toolsets.asset.AssetTools.save_assets",
                         json.dumps({"asset_paths": [V + "NS_SwapSmoke", V + "NS_SwapFlash", V + "NS_SwapArrival"]}))
    log.append("saved %s" % saved)
    return {"log": log}
