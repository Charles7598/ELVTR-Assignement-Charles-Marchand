# The mist of a raised soldier (designer, 2026-11-11): the corpse mist with ten times fewer and ten times smaller
# tongues; the outline overlay stays as it is. NS_SoldierMist is a copy of NS_CorpseMist (as the designer tuned it in
# the VFX Tweaker) with SpawnRate and the sprite sizes divided by FACTOR; tune it on its own afterwards.
# Run through the Unreal MCP ProgrammaticToolset, editor open. Re-running divides again only if the copy is remade:
# it copies NS_CorpseMist again when NS_SoldierMist does not exist, otherwise it leaves the values alone.
import json

N = "NiagaraToolsets.NiagaraToolset_System."
ASSETS = "editor_toolset.toolsets.asset.AssetTools."
SOURCE = "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"
TARGET = "/Game/DarkTouch/VFX/CorpseAura/NS_SoldierMist"
SYSTEM = TARGET + ".NS_SoldierMist"
FACTOR = 10.0
EMITTERS = ("Mist", "EdgeMist")
INPUTS = (("EmitterUpdateScript", "SpawnRate", "SpawnRate"),
          ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Min"),
          ("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Max"))


def call(tool, **kw):
    return execute_tool(tool, json.dumps(kw))["returnValue"]


def ref(em, script, module, stack=None):
    return {"system": {"refPath": SYSTEM}, "emitterName": em, "scriptName": script, "moduleName": module,
            "rendererIndex": -1, "inputNameStack": stack or []}


def read_float(em, script, module, name):
    for i in call(N + "GetModuleInputValues", moduleRef=ref(em, script, module))["inputs"]:
        if i["name"] == name:
            return float(i["value"]["value"]["value"])
    raise RuntimeError("no input %s in %s.%s" % (name, em, module))


def run():
    log = []
    if call(ASSETS + "exists", path=TARGET):
        return {"log": ["NS_SoldierMist exists: values left alone"]}
    if not call(ASSETS + "duplicate", path=SOURCE, new_path=TARGET):
        raise RuntimeError("could not copy " + SOURCE)
    for em in EMITTERS:
        for script, module, name in INPUTS:
            before = read_float(em, script, module, name)
            value = before / FACTOR
            call(N + "SetStackInputData", stackInputRef=ref(em, script, module, [name]),
                 inputData={"struct": {"refPath": "/Script/Niagara.NiagaraFloat"}, "value": {"value": value}})
            log.append("%s %s.%s %.2f -> %.2f (read back %.2f)" % (em, module, name, before, value, read_float(em, script, module, name)))
    log.append("saved %s" % call(ASSETS + "save_assets", asset_paths=[TARGET]))
    return {"log": log}
