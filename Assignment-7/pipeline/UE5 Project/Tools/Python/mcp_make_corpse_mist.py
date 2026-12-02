# Corpse rank aura mist (designer, 2026-11-11, concept): thin tongues of mist curling up from the corpse's body, in the
# rank's colour. Run through the Unreal MCP ProgrammaticToolset (execute_tool_script), editor open, after
# NS_CorpseMist was created from the RadialBurst template with two Fountain emitters (Mist, EdgeMist).
# Re-runnable for the settings (modules are added only when missing).
# WARNING: the designer tuned NS_CorpseMist in the VFX Tweaker (2026-11-11); the asset is now the reference for the
# numbers below (rate, life, size, forces). Re-running this whole script resets them: run only the part you need.
# - Born on the body's surface (SkeletalMeshLocation: its attach parent, the visible corpse), with a small upward push.
# - Rise slowly (AccelerationForce) and curl (CurlNoiseForce), fade out (the Fountain's ScaleColor curve).
# - Colour from the user parameters sent by ADTEnemyCharacter: AuraColor (Mist) / EdgeColor (EdgeMist) x Glow, alpha x
#   Fade. Material M_CorpseAuraMist (translucent, so a black aura darkens), sprites from the 2x2 tongue atlas.
import json
import re

N = "NiagaraToolsets.NiagaraToolset_System."
SYSTEM = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist.NS_CorpseMist"
MATERIAL = "/Game/DarkTouch/VFX/CorpseAura/M_CorpseAuraMist.M_CorpseAuraMist"
FLOAT = {"classStructOrEnum": {"refPath": "/Script/Niagara.NiagaraFloat"}}
COLOR = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.LinearColor"}}
SKEL = "/Niagara/Modules/Spawn/Location/V2/SkeletalMeshLocation.SkeletalMeshLocation"
ACCEL = "/Niagara/Modules/Update/Forces/AccelerationForce.AccelerationForce"
CURL = "/Niagara/Modules/Update/Forces/CurlNoiseForce.CurlNoiseForce"
SUBUV = "/Niagara/Modules/Update/SubUV/SubUVAnimation.SubUVAnimation"
SIZE = "/Niagara/Modules/Update/Size/ScaleSpriteSize.ScaleSpriteSize"
SOLVER = "/Niagara/Modules/Solvers/SolveForcesAndVelocity.SolveForcesAndVelocity"
# Per emitter: colour parameter, alpha, spawn rate, lifetime, sprite size (PLACEHOLDER values, tuned on screen).
EMITTERS = {
    "Mist": {"color": "AuraColor", "alpha": 0.55, "rate": 40.0, "life": (1.6, 2.8), "size": (40.0, 70.0)},
    "EdgeMist": {"color": "EdgeColor", "alpha": 0.4, "rate": 14.0, "life": (1.2, 2.0), "size": (25.0, 40.0)},
}
RISE = 45.0       # cm/s^2 upward
CURL_STRENGTH = 40.0
UP_SPEED = (5.0, 25.0)  # cm/s at birth
# A tongue never pops in (designer, W2-GP-35): born at 8 % size, full size at 35 % of its life, then it keeps swelling a
# little as it rises. Its fade in and out lives in M_CorpseAuraMist (ParticleRelativeTime): an HLSL expression reading
# Particles.NormalizedAge in ScaleColor's Scale Alpha always gave 0, so the particle alpha is kept flat here.
GROW_KEYS = ((0.0, 0.08), (0.35, 1.0), (1.0, 1.2))
# Tongues are born only on the body's bones (designer, 2026-11-11: one now and then spawned metres away). "All bones"
# also picked root and the ik_* bones: the visual mesh's retarget never moves them, so they stay standing at the spot
# where the Guard died while its body was thrown up to 1.3 m. Checked by DarkTouch.Enemy.CorpseShowsItsRankAura.
BODY_BONES = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "head",
              "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
              "thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"]
GUARD_MESH = "/Game/DarkTouch/Characters/Guard/SKM_Guard_AR.SKM_Guard_AR"


def call(tool, **kw):
    return execute_tool(N + tool, json.dumps(kw))


def f(v):
    return {"struct": {"refPath": "/Script/Niagara.NiagaraFloat"}, "value": {"value": v}}


def vec(x, y, z):
    return {"struct": {"refPath": "/Script/CoreUObject.Vector3f"}, "value": {"x": x, "y": y, "z": z}}


def hlsl(expr):
    return {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression"}, "value": {"hlslExpression": expr}}


def ref(emitter, script="", module="", stack=None):
    return {"system": {"refPath": SYSTEM}, "emitterName": emitter, "scriptName": script, "moduleName": module,
            "rendererIndex": -1, "inputNameStack": stack or []}


def try_(log, label, fn):
    try:
        fn()
        log.append("ok " + label)
    except Exception as e:
        log.append("FAIL " + label + ": " + str(e)[:220])


def modules(emitter, script):
    topo = str(call("GetEmitterTopology", emitterRef=ref(emitter)))
    i = topo.find("'scriptName': '" + script + "'")
    if i < 0:
        return []
    j = topo.find("'scriptName':", i + 1)
    return re.findall(r"'moduleName': '([^']+)'", topo[i:j if j > 0 else None])


def run():
    log = []
    variables = [{"name": "AuraColor", "type": COLOR, "defaultValue": {"struct": {"refPath": "/Script/CoreUObject.LinearColor"}, "value": {"r": 0.3, "g": 1.0, "b": 0.45, "a": 1.0}}, "description": "Rank colour"},
                 {"name": "EdgeColor", "type": COLOR, "defaultValue": {"struct": {"refPath": "/Script/CoreUObject.LinearColor"}, "value": {"r": 0.3, "g": 1.0, "b": 0.45, "a": 1.0}}, "description": "Rank edge colour"},
                 {"name": "Glow", "type": FLOAT, "defaultValue": f(3.0), "description": "Light given off"},
                 {"name": "Fade", "type": FLOAT, "defaultValue": f(1.0), "description": "Fade-in 0..1"}]
    existing = str(call("GetUserVariables", system={"refPath": SYSTEM}))
    missing = [v for v in variables if "'" + v["name"] + "'" not in existing and "User." + v["name"] not in existing]
    if missing:
        try_(log, "user variables " + ",".join(v["name"] for v in missing), lambda: call("AddUserVariables", system={"refPath": SYSTEM}, variablesToAdd=missing))
    for em, cfg in EMITTERS.items():
        # Clean-up of earlier runs: duplicated modules (Name001, Name002...) go.
        for script in ("ParticleSpawnScript", "ParticleUpdateScript"):
            for name in modules(em, script):
                if re.search(r"\d{3}$", name):
                    try_(log, em + " remove duplicate " + name, lambda s=script, n=name: call("RemoveModule", moduleToRemove=ref(em, s, n)))
        spawn = modules(em, "ParticleSpawnScript")
        update = modules(em, "ParticleUpdateScript")
        log.append(em + " spawn " + ",".join(spawn) + " | update " + ",".join(update))
        if "SkeletalMeshSurfaceLocation" in spawn:  # deprecated (needs SampleSkeletalMeshSurface): V2 instead
            try_(log, em + " remove old SkeletalMeshSurfaceLocation", lambda: call("RemoveModule", moduleToRemove=ref(em, "ParticleSpawnScript", "SkeletalMeshSurfaceLocation")))
            spawn = modules(em, "ParticleSpawnScript")
        if "SkeletalMeshLocation" not in spawn:
            try_(log, em + " add SkeletalMeshLocation", lambda: call("AddModule", moduleLocationRef=ref(em, "ParticleSpawnScript"), moduleAsset={"refPath": SKEL}))
        for path, name in ((ACCEL, "AccelerationForce"), (CURL, "CurlNoiseForce"), (SUBUV, "SubUVAnimation"), (SIZE, "ScaleSpriteSize")):
            if name not in update:
                try_(log, em + " add " + name, lambda p=path: call("AddModule", moduleLocationRef=ref(em, "ParticleUpdateScript"), moduleAsset={"refPath": p}))
        # The forces only count before the solver: move the solver to the end of the update stack.
        update = modules(em, "ParticleUpdateScript")
        if "SolveForcesAndVelocity" in update and update.index("SolveForcesAndVelocity") < update.index("CurlNoiseForce"):
            try_(log, em + " remove solver", lambda: call("RemoveModule", moduleToRemove=ref(em, "ParticleUpdateScript", "SolveForcesAndVelocity")))
            try_(log, em + " re-add solver last", lambda: call("AddModule", moduleLocationRef=ref(em, "ParticleUpdateScript"), moduleAsset={"refPath": SOLVER}))
        for script, name in (("ParticleSpawnScript", "ShapeLocation"), ("ParticleUpdateScript", "GravityForce")):
            try_(log, em + " disable " + name, lambda s=script, n=name: call("SetModuleEnabled", moduleRef=ref(em, s, n), bEnabled=False))
        try_(log, em + " enable ScaleSpriteSize", lambda: call("SetModuleEnabled", moduleRef=ref(em, "ParticleUpdateScript", "ScaleSpriteSize"), bEnabled=True))
        # --- settings
        def inp(script, module, stack, data):
            try_(log, em + "." + module + "." + "/".join(stack), lambda: call("SetStackInputData", stackInputRef=ref(em, script, module, stack), inputData=data))
        di = {"SourceMode": "Default", "PreviewMesh": {"refPath": GUARD_MESH}, "FilteredBones": BODY_BONES, "bExcludeBone": False}
        inp("ParticleSpawnScript", "SkeletalMeshLocation", ["Skeletal Mesh"],
            {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_DataInterface"}, "value": {"propertyValues": json.dumps(di)}})
        inp("ParticleSpawnScript", "SkeletalMeshLocation", ["Bone Sampling Mode"],
            {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"},
             "value": {"enum": {"refPath": "/Niagara/Enums/ENiagaraBoneSamplingMode.ENiagaraBoneSamplingMode"},
                       "enumName": "ENiagaraBoneSamplingMode::NewEnumerator0"}})  # Random (Filtered Bones)
        inp("EmitterUpdateScript", "SpawnRate", ["SpawnRate"], f(cfg["rate"]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Min"], f(cfg["life"][0]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Lifetime Max"], f(cfg["life"][1]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Color"],
            hlsl("float4(User.%s.rgb * User.Glow, %.2f * User.Fade)" % (cfg["color"], cfg["alpha"])))
        inp("ParticleSpawnScript", "InitializeParticle", ["Uniform Sprite Size Min"], f(cfg["size"][0]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Uniform Sprite Size Max"], f(cfg["size"][1]))
        inp("ParticleSpawnScript", "InitializeParticle", ["Sprite Rotation Angle Min"], f(-8.0))   # tongues stay upright
        inp("ParticleSpawnScript", "InitializeParticle", ["Sprite Rotation Angle Max"], f(8.0))
        inp("ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"], f(UP_SPEED[0]))
        inp("ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"], f(UP_SPEED[1]))
        inp("ParticleSpawnScript", "AddVelocity", ["Cone Angle"], f(15.0))
        inp("ParticleUpdateScript", "AccelerationForce", ["Acceleration"], vec(0.0, 0.0, RISE))
        inp("ParticleUpdateScript", "CurlNoiseForce", ["Noise Strength"], f(CURL_STRENGTH))
        inp("ParticleUpdateScript", "CurlNoiseForce", ["Noise Frequency"], f(0.03))
        inp("ParticleUpdateScript", "Drag", ["Drag"], f(1.5))
        inp("ParticleUpdateScript", "SubUVAnimation", ["Number Of Frames"], f(4.0))
        # One tongue of the 2x2 atlas per particle, kept for its whole life.
        inp("ParticleUpdateScript", "SubUVAnimation", ["SubUV Lookup Index"], hlsl("frac((float)Particles.UniqueID * 0.25 + 0.01)"))
        keys = [{"interpMode": "RCIM_Cubic", "tangentMode": "RCTM_Auto", "tangentWeightMode": "RCTWM_WeightedNone", "time": t, "value": v,
                 "arriveTangent": 0, "arriveTangentWeight": 0, "leaveTangent": 0, "leaveTangentWeight": 0} for t, v in GROW_KEYS]
        inp("ParticleUpdateScript", "ScaleSpriteSize", ["Uniform Curve Sprite Scale"],
            {"struct": {"refPath": "/Script/NiagaraEditor.NiagaraExt_StackInputData_DataInterface"}, "value": {"propertyValues": json.dumps(
                {"Curve": {"keys": keys, "preInfinityExtrap": "RCCE_Constant", "postInfinityExtrap": "RCCE_Constant"}})}})
        inp("ParticleUpdateScript", "ScaleColor", ["Scale Alpha"], hlsl("1.0"))
        try_(log, em + " renderer", lambda: call("SetRendererData",
             renderer={"system": {"refPath": SYSTEM}, "emitterName": em, "scriptName": "", "moduleName": "", "rendererIndex": 0, "inputNameStack": []},
             rendererData={"propertyValues": json.dumps({"Material": {"refPath": MATERIAL}, "SubImageSize": {"x": 2.0, "y": 2.0}})}))
        log.append(em + " now spawn " + ",".join(modules(em, "ParticleSpawnScript")) + " | update " + ",".join(modules(em, "ParticleUpdateScript")))
    return {"log": log}


