# Frenzy's raging aura (canon look, designer 2026-11-08: the soldiers' aura doubles in volume; concept 2026-11-15:
# flames of smoke in each soldier's rank colour; v2 2026-11-15: low and sparse). Run through the Unreal MCP ProgrammaticToolset
# (execute_tool_script), editor open. Re-runnable: every value is computed from NS_CorpseMist, never multiplied twice.
# NS_FrenzyAura is a copy of NS_CorpseMist (the rank mist a soldier already wears, in the colours the game sends:
# AuraColor, EdgeColor, Glow, Fade) with its own tongues: see SIZE, RATE, RISE, LIFE.
# It is then put in DA_SpellEffect_Frenzy (AuraSystem).
import json

N = "NiagaraToolsets.NiagaraToolset_System."
ASSETS = "editor_toolset.toolsets.asset.AssetTools."
OBJECTS = "editor_toolset.toolsets.object.ObjectTools."
SOURCE = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"
TARGET = "/Game/DarkTouch/VFX/Frenzy/NS_FrenzyAura"
SYSTEM = TARGET + ".NS_FrenzyAura"
SOURCE_SYSTEM = SOURCE + ".NS_CorpseMist"
EFFECT = "/Game/DarkTouch/Data/DA_SpellEffect_Frenzy"
FLOAT = "/Script/Niagara.NiagaraFloat"
VECTOR = "/Script/CoreUObject.Vector3f"
EMITTERS = ("Mist", "EdgeMist")
# v2 (designer, 2026-11-15, W2-GP-55: v1 rose too high and its many tongues were unreadable): few, short tongues
# that lick the body and stay on it, a little bigger than the corpse mist (the aura doubles in volume, canon).
SIZE = 1.3      # times the corpse mist's sprite size
RATE = 0.6      # times the corpse mist's tongues per second: fewer, so each one reads
RISE = 1.5      # times its upward acceleration: they lick upward without leaving the body
LIFE = 0.6      # times its lifetime: short, so they die on the body


def call(tool, **kw):
    return execute_tool(N + tool, json.dumps(kw))["returnValue"]


def ref(system, em, script="", module="", stack=None):
    return {"system": {"refPath": system}, "emitterName": em, "scriptName": script, "moduleName": module,
            "rendererIndex": -1, "inputNameStack": stack or []}


def try_(log, label, fn):
    try:
        fn()
        log.append("ok " + label)
    except Exception as e:
        log.append("FAIL " + label + ": " + str(e)[:220])


def read_input(system, em, script, module, name):
    for i in call("GetModuleInputValues", moduleRef=ref(system, em, script, module))["inputs"]:
        if i["name"] == name:
            return i["value"]["value"]
    raise RuntimeError("no input %s in %s.%s" % (name, em, module))


def f(v):
    return {"struct": {"refPath": FLOAT}, "value": {"value": v}}


def run():
    log = []
    if not execute_tool(ASSETS + "exists", json.dumps({"path": TARGET}))["returnValue"]:
        log.append("copy %s" % execute_tool(ASSETS + "duplicate", json.dumps({"path": SOURCE, "new_path": TARGET})))
    for em in EMITTERS:
        def inp(script, module, stack, data, em=em):
            try_(log, em + "." + module + "." + "/".join(stack), lambda: call("SetStackInputData", stackInputRef=ref(SYSTEM, em, script, module, stack), inputData=data))
        rate = float(read_input(SOURCE_SYSTEM, em, "EmitterUpdateScript", "SpawnRate", "SpawnRate")["value"])
        inp("EmitterUpdateScript", "SpawnRate", ["SpawnRate"], f(rate * RATE))
        for name in ("Uniform Sprite Size Min", "Uniform Sprite Size Max"):
            base = float(read_input(SOURCE_SYSTEM, em, "ParticleSpawnScript", "InitializeParticle", name)["value"])
            inp("ParticleSpawnScript", "InitializeParticle", [name], f(base * SIZE))
        for name in ("Lifetime Min", "Lifetime Max"):
            base = float(read_input(SOURCE_SYSTEM, em, "ParticleSpawnScript", "InitializeParticle", name)["value"])
            inp("ParticleSpawnScript", "InitializeParticle", [name], f(base * LIFE))
        acc = read_input(SOURCE_SYSTEM, em, "ParticleUpdateScript", "AccelerationForce", "Acceleration")
        inp("ParticleUpdateScript", "AccelerationForce", ["Acceleration"],
            {"struct": {"refPath": VECTOR}, "value": {"x": acc["x"] * RISE, "y": acc["y"] * RISE, "z": acc["z"] * RISE}})
        log.append("%s rate %.1f, rise %.0f" % (em, rate * RATE, acc["z"] * RISE))
    log.append("compile %s" % str(call("GetSystemCompileState", system={"refPath": SYSTEM}))[:160])
    log.append("saved %s" % execute_tool(ASSETS + "save_assets", json.dumps({"asset_paths": [TARGET]})))
    try_(log, "aura in the effect", lambda: execute_tool(OBJECTS + "set_properties", json.dumps({
        "instance": {"refPath": EFFECT + ".DA_SpellEffect_Frenzy"},
        "values": json.dumps({"AuraSystem": SYSTEM})})))
    log.append("saved %s" % execute_tool(ASSETS + "save_assets", json.dumps({"asset_paths": [EFFECT]})))
    return {"log": log}
