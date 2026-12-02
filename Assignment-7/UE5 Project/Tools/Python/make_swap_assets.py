"""Swap, first version (canon: swap places with a soldier; look from the designer's concept, 2026-11-13). Editor tooling
only, safe to run twice. Builds /Game/DarkTouch/VFX/Swap (thread and afterimage materials, copies of three Niagara systems
to tune afterwards with mcp_make_swap_vfx.py), imports the icon, makes DA_SpellEffect_Swap and DA_Spell_Swap and puts the
spell on the first free action bar key.
Only "swap places with a soldier", the camera travel and the smoke are canon; RANGE and COOLDOWN are provisional.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/Swap"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)  # #3FE0D0 (art-direction.md), linear

# Provisional, not in the canon.
RANGE = 3000.0
COOLDOWN = 15.0
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11)  # Q, E, R, F, Shift+Q, Shift+E, Shift+R

# Niagara copies: (new name, source). Tuned afterwards in the editor (mcp_make_swap_vfx.py).
SYSTEMS = (("NS_SwapSmoke", "/Game/DarkTouch/VFX/CorpseAura/NS_CorpseMist"),
           ("NS_SwapFlash", "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Impact"),
           ("NS_SwapArrival", "/Game/DarkTouch/VFX/Combat/NS_RawNova"))


def fail(msg):
    raise RuntimeError("PY_FAIL " + msg)


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        fail("could not save %s" % asset.get_name())


def load(path):
    asset = unreal.load_asset(path)
    if asset is None:
        fail("missing " + path)
    return asset


class Graph:
    """Small helper to build a material graph."""

    def __init__(self, name, blend, skeletal=False):
        path = VFX + "/" + name
        if EAL.does_asset_exist(path):
            self.mat = unreal.load_asset(path)
            MEL.delete_all_material_expressions(self.mat)
        else:
            self.mat = TOOLS.create_asset(name, VFX, unreal.Material, unreal.MaterialFactoryNew())
        self.mat.set_editor_property("blend_mode", blend)
        self.mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        if skeletal:
            self.mat.set_editor_property("used_with_skeletal_mesh", True)
            self.mat.set_editor_property("used_with_clothing", True)

    def node(self, cls, x, y):
        return MEL.create_material_expression(self.mat, cls, x, y)

    def scalar(self, name, value, x, y):
        n = self.node(unreal.MaterialExpressionScalarParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", value)
        return n

    def color(self, name, value, x, y):
        n = self.node(unreal.MaterialExpressionVectorParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", value)
        return n

    def op(self, cls, a, b, x, y):
        n = self.node(cls, x, y)
        MEL.connect_material_expressions(a, "", n, "A")
        MEL.connect_material_expressions(b, "", n, "B")
        return n

    def fresnel(self, power, x, y):
        f = self.node(unreal.MaterialExpressionFresnel, x, y)
        f.set_editor_property("base_reflect_fraction", 0.0)
        MEL.connect_material_expressions(self.scalar("RimPower", power, x - 250, y), "", f, "ExponentIn")
        return f

    def finish(self, emissive, opacity=None):
        MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        if opacity is not None:
            sat = self.node(unreal.MaterialExpressionSaturate, 400, 500)
            MEL.connect_material_expressions(opacity, "", sat, "")
            MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
        MEL.recompile_material(self.mat)
        save(self.mat)
        return self.mat


mul = unreal.MaterialExpressionMultiply
add = unreal.MaterialExpressionAdd

# --- The thread: additive cyan light, softer on the sides of the cylinder, faded by Opacity ---
g = Graph("M_SwapLink", unreal.BlendMode.BLEND_ADDITIVE)
core = g.node(unreal.MaterialExpressionOneMinus, -600, 200)
MEL.connect_material_expressions(g.fresnel(1.5, -800, 200), "", core, "")
light = g.op(mul, g.op(mul, g.color("LinkColor", CYAN, -600, -100), g.scalar("Intensity", 8.0, -600, 50), -400, 0), core, -200, 50)
link_mat = g.finish(g.op(mul, light, g.scalar("Opacity", 1.0, -200, 250), 0, 100))

# --- The afterimage: a dark shadow of the body, cyan on its outline, faded by Opacity ---
g = Graph("M_SwapAfterimage", unreal.BlendMode.BLEND_TRANSLUCENT, skeletal=True)
rim = g.fresnel(2.5, -900, 300)
fade = g.scalar("Opacity", 1.0, -200, 750)
glow = g.op(add, g.scalar("BodyGlow", 0.03, -600, 250), g.op(mul, rim, g.scalar("RimGlow", 5.0, -600, 400), -400, 350), -200, 300)
emissive = g.op(mul, g.color("GhostColor", CYAN, -600, 100), glow, 0, 200)
opacity = g.op(add, g.scalar("BodyOpacity", 0.55, -400, 550), g.op(mul, rim, g.scalar("RimOpacity", 0.45, -600, 650), -400, 650), -200, 600)
ghost_mat = g.finish(emissive, g.op(mul, opacity, fade, 0, 650))

# --- Niagara copies ---
systems = {}
for name, source in SYSTEMS:
    path = VFX + "/" + name
    if not EAL.does_asset_exist(path):
        if not EAL.duplicate_asset(source, path):
            fail("could not copy " + source)
    systems[name] = load(path)
    save(systems[name])

# --- Icon ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_Swap.png").replace("\\", "/"))
task.set_editor_property("destination_path", "/Game/DarkTouch/UI/SpellIcons")
task.set_editor_property("destination_name", "T_Icon_Swap")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
icon = load("/Game/DarkTouch/UI/SpellIcons/T_Icon_Swap")
icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
icon.set_editor_property("never_stream", True)
save(icon)


def data_asset(name, cls):
    path = DATA + "/" + name
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return TOOLS.create_asset(name, DATA, cls, factory)


# --- The spell ---
nova_effect = load(DATA + "/DA_SpellEffect_RawNova")
effect = data_asset("DA_SpellEffect_Swap", unreal.DTSpellEffect_Swap)
effect.set_editor_property("range", RANGE)
effect.set_editor_property("no_soldier_text", unreal.Text("Aucun de tes soldats sous le viseur (%d m max)" % int(RANGE / 100)))
effect.set_editor_property("link_mesh", load("/Engine/BasicShapes/Cylinder"))
effect.set_editor_property("link_material", link_mat)
effect.set_editor_property("rune_material", nova_effect.get_editor_property("zone_material"))
effect.set_editor_property("smoke_system", systems["NS_SwapSmoke"])
effect.set_editor_property("smoke_colors", {"AuraColor": unreal.LinearColor(0.004, 0.005, 0.007, 1.0), "EdgeColor": CYAN})
effect.set_editor_property("smoke_floats", {"Glow": 3.0, "Fade": 1.0})
effect.set_editor_property("flash_system", systems["NS_SwapFlash"])
effect.set_editor_property("arrival_system", systems["NS_SwapArrival"])
effect.set_editor_property("afterimage_material", ghost_mat)
effect.set_editor_property("cast_sounds", [])
effect.set_editor_property("swap_sounds", [load("/Game/DarkTouch/Audio/SW_Swap_Impact_1"), load("/Game/DarkTouch/Audio/SW_Swap_Impact_2")])
save(effect)

spell = data_asset("DA_Spell_Swap", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Swap"))
spell.set_editor_property("cast_time", 0.0)
spell.set_editor_property("cooldown", COOLDOWN)
spell.set_editor_property("castable_while_moving", True)
spell.set_editor_property("effect", effect)
spell.set_editor_property("icon", icon)
save(spell)

bar = load(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
while len(slots) < 12:
    slots.append(None)
if spell not in slots:
    free = [i for i in PREFERRED_SLOTS if slots[i] is None]
    if not free:
        fail("no free action bar slot for Swap")
    slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
unreal.log("PY_ SWAP bar " + " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)))
unreal.log("PY_DONE make_swap_assets")
