# Hunger's life drain (designer, 2026-11-14, W2-GP-48: "the smoke of the mob travels to the player to show that we take
# its vital energy; not the same smoke FX, a new one made for this"). Run through the Unreal MCP ProgrammaticToolset
# (execute_tool_script), editor open. Re-runnable: values are written, never multiplied twice.
# NS_HungerLifeDrain starts as a copy of NS_CorpseMist (the tongues of mist born on a body, in the rank colours that
# ADTHungerSequence sends: AuraColor, EdgeColor, Glow, Fade) and becomes a drain:
# - the mist no longer rises (AccelerationForce off); a PointAttractionForce pulls every tongue to User.Target, the
#   hero's hand, which the game updates each frame; tongues that reach it die (Kill Radius);
# - much denser for a moment (the game stops it after DrainTime), shorter lives, a little bigger.
import json
import re

N = "NiagaraToolsets.NiagaraToolset_System."
ASSETS = "editor_toolset.toolsets.asset.AssetTools."
SOURCE = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"
TARGET = "/Game/DarkTouch/VFX/Hunger/NS_HungerLifeDrain"
SYSTEM = TARGET + ".NS_HungerLifeDrain"
SOURCE_SYSTEM = SOURCE + ".NS_CorpseMist"
ATTRACT = "/Niagara/Modules/Update/Forces/V2/PointAttractionForce.PointAttractionForce"
SOLVER = "/Niagara/Modules/Solvers/SolveForcesAndVelocity.SolveForcesAndVelocity"
FLOAT = "/Script/Niagara.NiagaraFloat"
POSITION = "/Script/Niagara.NiagaraPosition"
EMITTERS = {"Mist": 260.0, "EdgeMist": 90.0}   # spawn rate while draining
SIZE = 1.3                                      # times the corpse mist's sprite size
LIFE = (0.9, 1.4)                               # seconds: long enough to reach the hand
STRENGTH = 2600.0
KILL_RADIUS = 45.0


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


def modules(em, script):
    topo = str(call("GetEmitterTopology", emitterRef=ref(SYSTEM, em)))
    i = topo.find("'scriptName': '" + script + "'")
    if i < 0:
        return []
    j = topo.find("'scriptName':", i + 1)
    return re.findall(r"'moduleName': '([^']+)'", topo[i:j if j > 0 else None])


def read_float(system, em, script, module, name):
    for i in call("GetModuleInputValues", moduleRef=ref(system, em, script, module))["inputs"]:
        if i["name"] == name:
            return float(i["value"]["value"]["value"])
    raise RuntimeError("no input %s in %s.%s" % (name, em, module))


def f(v):
    return {"struct": {"refPath": FLOAT}, "value": {"value": v}}


def run():
    log = []
    if not execute_tool(ASSETS + "exists", json.dumps({"path": TARGET}))["returnValue"]:
        log.append("copy %s" % execute_tool(ASSETS + "duplicate", json.dumps({"path": SOURCE, "new_path": TARGET})))
    existing = str(call("GetUserVariables", system={"refPath": SYSTEM}))
    if "Target" not in existing:
        try_(log, "user variable Target", lambda: call("AddUserVariables", system={"refPath": SYSTEM}, variablesToAdd=[
            {"name": "Target", "type": {"classStructOrEnum": {"refPath": POSITION}},
             "defaultValue": {"struct": {"refPath": POSITION}, "value": {"x": 0.0, "y": 0.0, "z": 0.0}},
             "description": "World position the drained smoke flies to (the hero's hand)"}]))
    for em, rate in EMITTERS.items():
        def inp(script, module, stack, data, em=em):
            try_(log, em + "." + module + "." + "/".join(stack), lambda: call("SetStackInputData", stackInputRef=ref(SYSTEM, em, script, module, stack), inputData=data))
        try_(log, em + " no rise", lambda: call("SetModuleEnabled", moduleRef=ref(SYSTEM, em, "ParticleUpdateScript", "AccelerationForce"), bEnabled=False))
        update = modules(em, "ParticleUpdateScript")
        if "PointAttractionForce" not in update:
            try_(log, em + " add attraction", lambda: call("AddModule", moduleLocationRef=ref(SYSTEM, em, "ParticleUpdateScript"), moduleAsset={"refPath": ATTRACT}))
            # The forces only count before the solver: put the solver back at the end.
            try_(log, em + " remove solver", lambda: call("RemoveModule", moduleToRemove=ref(SYSTEM, em, "ParticleUpdateScript", "SolveForcesAndVelocity")))
            try_(log, em + " re-add solver", lambda: call("AddModule", moduleLocationRef=ref(SYSTEM, em, "ParticleUpdateScript"), moduleAsset={"refPath": SOLVER}))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attractor Position"],
            {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked"},
             "value": {"linkedVariable": {"name": "User.Target", "type": {"classStructOrEnum": {"refPath": POSITION}}}}})
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attraction Strength"], f(STRENGTH))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attraction Radius"], f(100000.0))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Kill Within Radius"], {"struct": {"refPath": "/Script/Niagara.NiagaraBool"}, "value": {"value": True}})
        inp("ParticleUpdateScript", "PointAttractionForce", ["Kill Radius"], f(KILL_RADIUS))
        inp("EmitterUpdateScript", "SpawnRate", ["SpawnRate"], f(rate))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Min"], f(LIFE[0]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Max"], f(LIFE[1]))
        for name in ("Uniform Sprite Size Min", "Uniform Sprite Size Max"):
            base = read_float(SOURCE_SYSTEM, em, "ParticleSpawnScript", "InitializeParticle", name)
            inp("ParticleSpawnScript", "InitializeParticle", [name], f(base * SIZE))
        log.append(em + " update: " + ", ".join(modules(em, "ParticleUpdateScript")))
    log.append("compile %s" % str(call("GetSystemCompileState", system={"refPath": SYSTEM}))[:300])
    log.append("saved %s" % execute_tool(ASSETS + "save_assets", json.dumps({"asset_paths": [TARGET]})))
    return {"log": log}
