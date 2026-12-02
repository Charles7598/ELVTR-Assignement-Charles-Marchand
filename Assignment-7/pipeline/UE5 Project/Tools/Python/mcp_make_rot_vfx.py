# Rot VFX, first candidate (designer's concept, 2026-11-13). Run through the Unreal MCP ProgrammaticToolset
# (execute_tool_script), editor open, after make_rot_assets.py made the copies in /Game/DarkTouch/VFX/Rot.
# Re-runnable: every value is set from the source system's value or written as is, never multiplied twice.
# - NS_RotMist (copy of NS_SoldierMist): the corpse mist's tongues born on the body, MIST_RATE and MIST_SIZE times
#   those of NS_CorpseMist: dark smoke peeling off the cursed body. Colours from DA_SpellEffect_Rot (MistColors).
# - NS_RotPulse (copy of NS_Deathbolt_Impact): a small burst at the strike at each tick (PULSE_* counts).
# - NS_RotStrike (copy of NS_Deathbolt_Impact): the mark where the curse strikes, as is (not used since 2026-11-13).
# - NS_RotStrikeSmoke (copy of NS_CorpseMist): the spike of smoke at the first strike, STRIKE_RATE / STRIKE_SIZE times.
import json

N = "NiagaraToolsets.NiagaraToolset_System."
V = "/Game/DarkTouch/VFX/Rot/"
SOURCE_MIST = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist.NS_CorpseMist"
MIST = V + "NS_RotMist.NS_RotMist"
PULSE = V + "NS_RotPulse.NS_RotPulse"
STRIKE_SMOKE = V + "NS_RotStrikeSmoke.NS_RotStrikeSmoke"
# The spike of smoke at the first strike (designer, 2026-11-13): the corpse mist, much denser and bigger, for a moment.
STRIKE_RATE = 20.0
STRIKE_SIZE = 2.2
MIST_RATE = 0.6
MIST_SIZE = 0.8
PULSE_SPARKS = 40
PULSE_TRAILS = 4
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
        for script, module, name, factor in (("EmitterUpdateScript", "SpawnRate", "SpawnRate", MIST_RATE),
                                             ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Min", MIST_SIZE),
                                             ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Max", MIST_SIZE)):
            base = read_float(SOURCE_MIST, em, script, module, name)
            set_value(MIST, em, script, module, [name], FLOAT, base * factor, log)
            strike = STRIKE_RATE if module == "SpawnRate" else STRIKE_SIZE
            set_value(STRIKE_SMOKE, em, script, module, [name], FLOAT, base * strike, log)
    set_value(PULSE, "OmnidirectionalBurst", "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], INT, PULSE_SPARKS, log)
    set_value(PULSE, "Ribbon_Trail_Leader", "EmitterUpdateScript", "SpawnBurst_Instantaneous", ["Spawn Count"], INT, PULSE_TRAILS, log)
    saved = execute_tool("editor_toolset.toolsets.asset.AssetTools.save_assets",
                         json.dumps({"asset_paths": [V + "NS_RotMist", V + "NS_RotPulse", V + "NS_RotStrike", V + "NS_RotStrikeSmoke"]}))
    log.append("saved %s" % saved)
    return {"log": log}
