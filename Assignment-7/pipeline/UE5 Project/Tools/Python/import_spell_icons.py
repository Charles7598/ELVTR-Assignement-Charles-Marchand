"""Imports the placeholder spell icons (Art/UI/SpellIcons, drawn by make_spell_icons.ps1) as UI textures and sets each
spell's Icon. Editor tooling only. Run headless with the editor closed:
powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script import_spell_icons.py
Re-runnable: re-importing replaces the textures in place."""
import os
import unreal

SPELLS = ["Deathbolt", "UnholyImpale", "RawNova", "Splinters", "Grasp", "Raise", "Reap"]
# Spells that show another spell's icon (the two clicks of Reap show Reap's jaws on the cast bar).
SHARED = {"ReapSpirit": "Reap", "ReapFlesh": "Reap"}
SRC = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", "..", "..", "Art", "UI", "SpellIcons"))
DEST = "/Game/DarkTouch/UI/SpellIcons"
DATA = "/Game/DarkTouch/Data/"

tasks = []
for name in SPELLS:
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, "T_Icon_%s.png" % name)
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

done = []
for name in SPELLS:
    tex = unreal.load_asset("%s/T_Icon_%s" % (DEST, name))
    if not tex:
        raise RuntimeError("PY_FAIL icon not imported: " + name)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("never_stream", True)
    spell = unreal.load_asset(DATA + "DA_Spell_" + name)
    if not spell:
        raise RuntimeError("PY_FAIL no spell asset DA_Spell_" + name)
    spell.set_editor_property("icon", tex)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    unreal.EditorAssetLibrary.save_loaded_asset(spell)
    done.append(name)
for name, source in SHARED.items():
    spell = unreal.load_asset(DATA + "DA_Spell_" + name)
    if not spell:
        raise RuntimeError("PY_FAIL no spell asset DA_Spell_" + name)
    spell.set_editor_property("icon", unreal.load_asset("%s/T_Icon_%s" % (DEST, source)))
    unreal.EditorAssetLibrary.save_loaded_asset(spell)
    done.append(name)
unreal.log("PY_DONE icons set on %s" % done)
