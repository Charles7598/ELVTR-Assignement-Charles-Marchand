"""The default action bar (DA_ActionBar_Default), as the designer laid it out in play (2026-11-15). Slot order is the
canon's key order: A, E, R, F, 1, 2, 3, 4, 5, then Shift + the same. Editor tooling only.
usage: run_ue_python.ps1 -Script set_default_action_bar.py   (editor closed)"""
import unreal

DATA = "/Game/DarkTouch/Data"
LAYOUT = [  # slot index: key -> spell
    "Rot",            # 0  A
    "Splinters",      # 1  E
    "Swap",           # 2  R
    "Reap",           # 3  F
    "PowerOfBelow",   # 4  1
    "RawNova",        # 5  2
    "Deathbolt",      # 6  3 (canon: Deathbolt on the key labelled 3)
    "UnholyImpale",   # 7  4
    "Grasp",          # 8  5
    "Raise",          # 9  Shift+A
    "Hunger",         # 10 Shift+E
    "Frenzy",         # 11 Shift+R
]

bar = unreal.load_asset(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
for i, name in enumerate(LAYOUT):
    spell = unreal.load_asset("%s/DA_Spell_%s" % (DATA, name))
    if spell is None:
        raise RuntimeError("PY_FAIL missing DA_Spell_" + name)
    while len(slots) <= i:
        slots.append(None)
    slots[i] = spell
bar.set_editor_property("slots", slots)
if not unreal.EditorAssetLibrary.save_loaded_asset(bar, False):
    raise RuntimeError("PY_FAIL could not save DA_ActionBar_Default")
unreal.log("PY_ BAR %s" % " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)))
unreal.log("PY_DONE set_default_action_bar")
