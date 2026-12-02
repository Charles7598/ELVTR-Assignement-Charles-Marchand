"""Hunger, first version (canon rule; look from the designer's concept, 2026-11-14). Editor tooling only, safe to run twice.
Imports the jaw (Tools/Blender/vfx/make_hunger_jaw.py), builds /Game/DarkTouch/VFX/Hunger (M_HungerJaw, M_HungerHealGlow,
copies of the Deathbolt impact for the bite flash and of the Deathbolt trail for the life stream), imports the icon,
makes DA_SpellEffect_Hunger and DA_Spell_Hunger and puts the spell on the first free key.
Canon: instant, own soldiers only, heal = remaining health capped 30/40/50/60 % by rank, 10 s cooldown, castable while
moving, the soldier becomes a corpse again. RANGE and the timings are provisional.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/Hunger"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)  # #3FE0D0 (art-direction.md), linear

RANGE = 3000.0     # provisional, like Swap
COOLDOWN = 10.0    # canon
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11)

SYSTEMS = (("NS_HungerFlash", "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Impact"),
           ("NS_HungerStream", "/Game/DarkTouch/VFX/Deathbolt/NS_Deathbolt_Trail"))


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


def run_import(filename, destination, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename.replace("\\", "/"))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    return load(destination + "/" + name)


class Graph:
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

    def op(self, cls, a, b, x, y, a_out="", b_out=""):
        n = self.node(cls, x, y)
        MEL.connect_material_expressions(a, a_out, n, "A")
        MEL.connect_material_expressions(b, b_out, n, "B")
        return n

    def fresnel(self, power, x, y):
        f = self.node(unreal.MaterialExpressionFresnel, x, y)
        f.set_editor_property("base_reflect_fraction", 0.0)
        MEL.connect_material_expressions(self.scalar("RimPower", power, x - 250, y), "", f, "ExponentIn")
        return f

    def finish(self, emissive, opacity):
        MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        sat = self.node(unreal.MaterialExpressionSaturate, 400, 500)
        MEL.connect_material_expressions(opacity, "", sat, "")
        MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
        MEL.recompile_material(self.mat)
        save(self.mat)
        return self.mat


mul, add = unreal.MaterialExpressionMultiply, unreal.MaterialExpressionAdd

# --- The jaw ---
fbx = unreal.FbxImportUI()
fbx.set_editor_property("import_mesh", True)
fbx.set_editor_property("import_materials", False)
fbx.set_editor_property("import_textures", False)
fbx.set_editor_property("import_as_skeletal", False)
fbx.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
static = fbx.get_editor_property("static_mesh_import_data")
static.set_editor_property("combine_meshes", True)
static.set_editor_property("auto_generate_collision", False)
static.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
static.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
if EAL.does_asset_exist(VFX + "/SM_HungerJaw"):
    EAL.delete_asset(VFX + "/SM_HungerJaw")
jaw = run_import(os.path.join(PROJECT, "SourceArt", "VFX", "Hunger", "SM_HungerJaw.fbx"), VFX, "SM_HungerJaw", fbx)

# Jaw material: spectral cyan, the fang tips burning (vertex colour R), a bright rim; faded by Opacity.
g = Graph("M_HungerJaw", unreal.BlendMode.BLEND_TRANSLUCENT)
vcol = g.node(unreal.MaterialExpressionVertexColor, -1200, 0)
tips = g.op(add, g.scalar("BandGlow", 0.35, -1000, -100), g.op(mul, vcol, g.scalar("TipGlow", 1.6, -1200, 150), -1000, 100, "R"), -800, 0)
rim = g.op(mul, g.fresnel(2.0, -1000, 300), g.scalar("RimGlow", 2.0, -1000, 400), -800, 300)
glow = g.op(mul, g.op(add, tips, rim, -600, 100), g.scalar("Intensity", 5.0, -600, 250), -400, 150)
emissive = g.op(mul, g.color("JawColor", CYAN, -400, -100), glow, -200, 0)
fade = g.scalar("Opacity", 1.0, -400, 500)
jaw_mat = g.finish(emissive, g.op(mul, g.op(add, g.scalar("BodyOpacity", 0.75, -600, 550), rim, -400, 600), fade, 0, 550))
jaw.set_material(0, jaw_mat)
save(jaw)

# Heal glow: a cyan rim over the hero's body, faded by Opacity.
g = Graph("M_HungerHealGlow", unreal.BlendMode.BLEND_TRANSLUCENT, skeletal=True)
rim = g.fresnel(2.0, -900, 300)
fade = g.scalar("Opacity", 1.0, -400, 600)
emissive = g.op(mul, g.color("GlowColor", CYAN, -600, 0), g.op(add, g.scalar("BodyGlow", 0.4, -800, 150), g.op(mul, rim, g.scalar("RimGlow", 6.0, -900, 450), -600, 350), -400, 250), -200, 100)
glow_mat = g.finish(emissive, g.op(mul, g.op(add, g.scalar("BodyOpacity", 0.15, -600, 550), rim, -400, 550), fade, 0, 550))

# --- Niagara copies ---
systems = {}
for name, source in SYSTEMS:
    p = VFX + "/" + name
    if not EAL.does_asset_exist(p):
        if not EAL.duplicate_asset(source, p):
            fail("could not copy " + source)
    systems[name] = load(p)
    save(systems[name])

# --- Icon ---
icon = run_import(os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_Hunger.png"), "/Game/DarkTouch/UI/SpellIcons", "T_Icon_Hunger")
icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
icon.set_editor_property("never_stream", True)
save(icon)


def data_asset(name, cls):
    p = DATA + "/" + name
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return TOOLS.create_asset(name, DATA, cls, factory)


# --- The spell ---
effect = data_asset("DA_SpellEffect_Hunger", unreal.DTSpellEffect_Hunger)
effect.set_editor_property("range", RANGE)
effect.set_editor_property("no_soldier_text", unreal.Text("Aucun de tes soldats sous le viseur (%d m max)" % int(RANGE / 100)))
effect.set_editor_property("jaw_mesh", jaw)
effect.set_editor_property("jaw_material", jaw_mat)
effect.set_editor_property("flash_system", systems["NS_HungerFlash"])
effect.set_editor_property("drain_trail_system", load(VFX + "/NS_HungerDrainTrail"))  # mcp_make_hunger_trail.py: the trail of one wisp (W2-GP-49)
effect.set_editor_property("drain_glow", 2.5)
effect.set_editor_property("drain_arc", 35.0)     # designer, 2026-11-14: straighter toward the hero
effect.set_editor_property("drain_spread", 25.0)
effect.set_editor_property("heal_glow_material", glow_mat)
# SND-018 is still to generate: Reap's bites stand in for it (the same fangs) until it is.
effect.set_editor_property("bite_sounds", [load("/Game/DarkTouch/Audio/SW_Reap_Impact_%d" % i) for i in range(1, 5)])
effect.set_editor_property("heal_sounds", [])   # SND-019, still to generate.
effect.set_editor_property("cast_sounds", [])
save(effect)

spell = data_asset("DA_Spell_Hunger", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Hunger"))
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
        fail("no free action bar slot for Hunger")
    slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
b = jaw.get_bounding_box()
unreal.log("PY_ HUNGER jaw %s %s bar %s" % (b.min, b.max, " ".join("%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots))))
unreal.log("PY_DONE make_hunger_assets")
