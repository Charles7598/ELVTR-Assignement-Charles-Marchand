# Hunger's drain trail (designer, 2026-11-14, W2-GP-49: "I don't see the smoke going to the hand"). Run through the
# Unreal MCP ProgrammaticToolset (execute_tool_script), editor open. Re-runnable: values are written, never multiplied.
# NS_HungerDrainTrail is the smoke one wisp leaves behind as the game flies it from the soldier's body to the hero's
# hand (ADTHungerSequence moves several of them along arcs). It starts as a copy of NS_CorpseMist (the same tongues of
# mist, in the colours the game sends: AuraColor, EdgeColor, Glow, Fade) and changes to:
# - born on the system's own position (ShapeLocation, a small sphere) instead of a body, simulated in the world, so
#   a moving system leaves a trail of smoke;
# - no rise (AccelerationForce off), short lives, dense, bigger tongues: a thick, readable trail.
import json

N = "NiagaraToolsets.NiagaraToolset_System."
ASSETS = "editor_toolset.toolsets.asset.AssetTools."
SOURCE = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"
TARGET = "/Game/DarkTouch/VFX/Hunger/NS_HungerDrainTrail"
SYSTEM = TARGET + ".NS_HungerDrainTrail"
SOURCE_SYSTEM = SOURCE + ".NS_CorpseMist"
FLOAT = "/Script/Niagara.NiagaraFloat"
EMITTERS = {"Mist": 40.0, "EdgeMist": 16.0}   # tongues per second, per wisp (designer, 2026-11-14: fewer entities)
SIZE = 0.8                                     # times the corpse mist's sprite size (stretched along the flight)
LIFE = (0.35, 0.6)                             # seconds: the trail stays short behind the wisp
RADIUS = 9.0                                   # cm, the sphere the tongues are born in
# Designer, 2026-11-14: the smoke must turn and stretch toward the player. Each tongue starts with the wisp's own
# velocity (User.Flight, sent by ADTHungerSequence), the sprites are aligned to their velocity and stretched with speed.
VECTOR = "/Script/CoreUObject.Vector3f"
BY_SPEED = "/Niagara/Modules/Update/Size/ScaleSpriteSizeBySpeed.ScaleSpriteSizeBySpeed"
STRETCH = (0.8, 2.2)       # sprite size factor (x across, y along the velocity) at full speed
SPEED_FOR_STRETCH = 700.0  # cm/s at which the stretch is full
DRAG = 4.0   # strong: the smoke brakes instead of carrying on through the hero (designer, 2026-11-15)
# Designer, 2026-11-15: the hand is the smoke's centre of gravity; a tongue dies within KILL_RADIUS of it.
POSITION = "/Script/Niagara.NiagaraPosition"
ATTRACT = "/Niagara/Modules/Update/Forces/V2/PointAttractionForce.PointAttractionForce"
SOLVER = "/Niagara/Modules/Solvers/SolveForcesAndVelocity.SolveForcesAndVelocity"
GRAVITY = 350.0
KILL_RADIUS = 40.0
CURL = 6.0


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
    if "Flight" not in existing:
        try_(log, "user variable Flight", lambda: call("AddUserVariables", system={"refPath": SYSTEM}, variablesToAdd=[
            {"name": "Flight", "type": {"classStructOrEnum": {"refPath": VECTOR}},
             "defaultValue": {"struct": {"refPath": VECTOR}, "value": {"x": 0.0, "y": 0.0, "z": 0.0}},
             "description": "Velocity the smoke is born with (the wisp's flight toward the hero)"}]))
    for em, rate in EMITTERS.items():
        def inp(script, module, stack, data, em=em):
            try_(log, em + "." + module + "." + "/".join(stack), lambda: call("SetStackInputData", stackInputRef=ref(SYSTEM, em, script, module, stack), inputData=data))
        try_(log, em + " not on a body", lambda: call("SetModuleEnabled", moduleRef=ref(SYSTEM, em, "ParticleSpawnScript", "SkeletalMeshLocation"), bEnabled=False))
        try_(log, em + " born on the wisp", lambda: call("SetModuleEnabled", moduleRef=ref(SYSTEM, em, "ParticleSpawnScript", "ShapeLocation"), bEnabled=True))
        try_(log, em + " no rise", lambda: call("SetModuleEnabled", moduleRef=ref(SYSTEM, em, "ParticleUpdateScript", "AccelerationForce"), bEnabled=False))
        inp("ParticleSpawnScript", "ShapeLocation", ["Sphere Radius"], f(RADIUS))
        inp("EmitterUpdateScript", "SpawnRate", ["SpawnRate"], f(rate))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Min"], f(LIFE[0]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Max"], f(LIFE[1]))
        for name in ("Uniform Sprite Size Min", "Uniform Sprite Size Max"):
            base = read_float(SOURCE_SYSTEM, em, "ParticleSpawnScript", "InitializeParticle", name)
            inp("ParticleSpawnScript", "InitializeParticle", [name], f(base * SIZE))
        # Born with the wisp's velocity: linear mode, Velocity = User.Flight.
        inp("ParticleSpawnScript", "AddVelocity", ["Velocity Mode"], {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"},
            "value": {"enum": {"refPath": "/Niagara/Enums/Utility/ENiagara_VelocityMode.ENiagara_VelocityMode"}, "enumName": "ENiagara_VelocityMode::NewEnumerator0"}})
        inp("ParticleSpawnScript", "AddVelocity", ["Velocity"], {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked"},
            "value": {"linkedVariable": {"name": "User.Flight", "type": {"classStructOrEnum": {"refPath": VECTOR}}}}})
        inp("ParticleUpdateScript", "Drag", ["Drag"], f(DRAG))
        inp("ParticleUpdateScript", "CurlNoiseForce", ["Noise Strength"], f(CURL))
        if "ScaleSpriteSizeBySpeed" not in str(call("GetEmitterTopology", emitterRef=ref(SYSTEM, em))):
            try_(log, em + " add stretch", lambda: call("AddModule", moduleLocationRef=ref(SYSTEM, em, "ParticleUpdateScript"), moduleAsset={"refPath": BY_SPEED}))
        inp("ParticleUpdateScript", "ScaleSpriteSizeBySpeed", ["Velocity Threshold"], f(SPEED_FOR_STRETCH))
        inp("ParticleUpdateScript", "ScaleSpriteSizeBySpeed", ["Max Scale Factor"], {"struct": {"refPath": "/Script/CoreUObject.Vector2f"}, "value": {"x": STRETCH[0], "y": STRETCH[1]}})
        try_(log, em + " sprites along their velocity", lambda: call("SetRendererData",
             renderer=ref(SYSTEM, em) | {"rendererIndex": 0}, rendererData={"propertyValues": json.dumps({"Alignment": "VelocityAligned"})}))
        mode = str(call("GetStackInputData", stackInputRef=ref(SYSTEM, em, "ParticleSpawnScript", "AddVelocity", ["Velocity Mode"])))
        log.append(em + " velocity mode " + (mode[mode.find("displayName"):mode.find("displayName") + 40] if "displayName" in mode else mode[-80:]))
    # Designer, 2026-11-15 (W2-GP-50): the smoke stops on the hero, it never goes through him. The hand is its centre
    # of gravity (User.Target, sent by ADTHungerSequence): every tongue is pulled to it and dies when it gets there.
    existing = str(call("GetUserVariables", system={"refPath": SYSTEM}))
    if "Target" not in existing:
        try_(log, "user variable Target", lambda: call("AddUserVariables", system={"refPath": SYSTEM}, variablesToAdd=[
            {"name": "Target", "type": {"classStructOrEnum": {"refPath": POSITION}},
             "defaultValue": {"struct": {"refPath": POSITION}, "value": {"x": 0.0, "y": 0.0, "z": 0.0}},
             "description": "World position the smoke falls into and dies at (the hero's hand)"}]))
    for em in EMITTERS:
        def inp(script, module, stack, data, em=em):
            try_(log, em + "." + module + "." + "/".join(stack), lambda: call("SetStackInputData", stackInputRef=ref(SYSTEM, em, script, module, stack), inputData=data))
        if "PointAttractionForce" not in str(call("GetEmitterTopology", emitterRef=ref(SYSTEM, em))):
            try_(log, em + " add attraction", lambda: call("AddModule", moduleLocationRef=ref(SYSTEM, em, "ParticleUpdateScript"), moduleAsset={"refPath": ATTRACT}))
            # The forces only count before the solver: put the solver back after the attraction.
            try_(log, em + " remove solver", lambda: call("RemoveModule", moduleToRemove=ref(SYSTEM, em, "ParticleUpdateScript", "SolveForcesAndVelocity")))
            try_(log, em + " re-add solver", lambda: call("AddModule", moduleLocationRef=ref(SYSTEM, em, "ParticleUpdateScript"), moduleAsset={"refPath": SOLVER}))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attractor Position"],
            {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked"},
             "value": {"linkedVariable": {"name": "User.Target", "type": {"classStructOrEnum": {"refPath": POSITION}}}}})
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attraction Strength"], f(GRAVITY))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Attraction Radius"], f(100000.0))
        inp("ParticleUpdateScript", "PointAttractionForce", ["Kill Within Radius"], {"struct": {"refPath": "/Script/Niagara.NiagaraBool"}, "value": {"value": True}})
        inp("ParticleUpdateScript", "PointAttractionForce", ["Kill Radius"], f(KILL_RADIUS))
    log.append("compile %s" % str(call("GetSystemCompileState", system={"refPath": SYSTEM}))[:200])
    log.append("saved %s" % execute_tool(ASSETS + "save_assets", json.dumps({"asset_paths": [TARGET]})))
    return {"log": log}
