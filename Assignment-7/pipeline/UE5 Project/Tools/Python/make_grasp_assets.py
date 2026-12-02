"""Grasp, first version (designer 2026-11-08, concept 2026-11-09). Editor tooling only, safe to run twice.
Imports the ghost arm (Tools/Blender/vfx/make_grasp_arm.py), builds its material M_GraspArm, the two data assets, sets the
icon and puts the spell on key 5.
Only the root (4 s), the 3 pairs of arms and the click to launch are canon; the other numbers are provisional, see DAMAGE etc. below.
usage: run_ue_python.ps1 -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
VFX = "/Game/DarkTouch/VFX/Grasp"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(PROJECT)
CYAN = unreal.LinearColor(0.050, 0.745, 0.630, 1.0)  # #3FE0D0 (art-direction.md), linear

# Provisional, not in the canon (W2-GP-25).
DAMAGE = 30.0
RADIUS = 600.0
MAX_RANGE = 3000.0
CAST_TIME = 0.0  # Designer 2026-11-09, W2-GP-25: no cast, the key shows the zone and a left click launches it.
COOLDOWN = 20.0
KEY_5_SLOT = 8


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
    asset = unreal.load_asset(destination + "/" + name)
    if asset is None:
        raise RuntimeError("PY_FAIL could not import " + filename)
    return asset


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        raise RuntimeError("PY_FAIL could not save %s" % asset.get_name())


# --- The arm ---
fbx = unreal.FbxImportUI()
fbx.set_editor_property("import_mesh", True)
fbx.set_editor_property("import_materials", False)
fbx.set_editor_property("import_textures", False)
fbx.set_editor_property("import_as_skeletal", False)
fbx.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
static = fbx.get_editor_property("static_mesh_import_data")
static.set_editor_property("combine_meshes", True)
static.set_editor_property("auto_generate_collision", False)
static.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
arm = run_import(os.path.join(PROJECT, "SourceArt", "VFX", "Grasp", "SM_GraspArm.fbx"), VFX, "SM_GraspArm", fbx)

# --- Its material: a translucent ghost, bright on its outline, with light flowing up along it ---
MAT_PATH = VFX + "/M_GraspArm"
if EAL.does_asset_exist(MAT_PATH):
    mat = unreal.load_asset(MAT_PATH)
    MEL.delete_all_material_expressions(mat)
else:
    mat = TOOLS.create_asset("M_GraspArm", VFX, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)


def node(cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def op(cls, a, b, x, y):
    n = node(cls, x, y)
    MEL.connect_material_expressions(a, "", n, "A")
    MEL.connect_material_expressions(b, "", n, "B")
    return n


add = unreal.MaterialExpressionAdd
mul = unreal.MaterialExpressionMultiply

fresnel = node(unreal.MaterialExpressionFresnel, -900, 300)
fresnel.set_editor_property("base_reflect_fraction", 0.0)
MEL.connect_material_expressions(scalar("RimPower", 3.5, -1150, 300), "", fresnel, "ExponentIn")

world = node(unreal.MaterialExpressionWorldPosition, -1400, -300)
height = node(unreal.MaterialExpressionComponentMask, -1200, -300)
height.set_editor_property("r", False)
height.set_editor_property("g", False)
height.set_editor_property("b", True)
height.set_editor_property("a", False)
MEL.connect_material_expressions(world, "", height, "")
time_node = node(unreal.MaterialExpressionTime, -1400, -150)
flow_time = op(mul, time_node, scalar("FlowSpeed", 0.9, -1400, -60), -1200, -120)
along = op(mul, height, scalar("FlowFrequency", 0.03, -1200, -220), -1000, -280)
phase = op(unreal.MaterialExpressionSubtract, along, flow_time, -800, -220)
wave = node(unreal.MaterialExpressionSine, -600, -220)
MEL.connect_material_expressions(phase, "", wave, "")
flow = op(add, scalar("FlowBase", 1.0, -600, -80), op(mul, wave, scalar("FlowAmount", 0.35, -600, 0), -400, -100), -200, -120)

tint = node(unreal.MaterialExpressionVectorParameter, -600, 150)
tint.set_editor_property("parameter_name", "ArmColor")
tint.set_editor_property("default_value", CYAN)
# W2-GP-27: a dark body, the glow only on the outline.
glow = op(add, scalar("BodyGlow", 0.12, -600, 300), op(mul, fresnel, scalar("RimGlow", 6.0, -600, 400), -400, 350), -200, 300)
emissive = op(mul, op(mul, tint, glow, 0, 200), flow, 200, 100)

opacity = op(add, scalar("BodyOpacity", 0.7, -200, 550), op(mul, fresnel, scalar("RimOpacity", 0.3, -200, 650), 0, 600), 200, 550)
clamped = node(unreal.MaterialExpressionSaturate, 400, 550)
MEL.connect_material_expressions(opacity, "", clamped, "")

MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(clamped, "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(mat)
save(mat)
arm.set_material(0, mat)
save(arm)

# --- The spell: same zone and burst as Raw Nova for now ---
nova_effect = unreal.load_asset(DATA + "/DA_SpellEffect_RawNova")
sound = unreal.load_asset("/Game/DarkTouch/Audio/SW_Grasp")
if nova_effect is None or sound is None:
    raise RuntimeError("PY_FAIL Raw Nova effect or SW_Grasp missing")


def data_asset(name, cls):
    path = DATA + "/" + name
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return TOOLS.create_asset(name, DATA, cls, factory)


effect = data_asset("DA_SpellEffect_Grasp", unreal.DTSpellEffect_GroundRoot)
effect.set_editor_property("damage", DAMAGE)
effect.set_editor_property("radius", RADIUS)
effect.set_editor_property("max_range", MAX_RANGE)
effect.set_editor_property("root_duration", 4.0)
effect.set_editor_property("zone_material", nova_effect.get_editor_property("zone_material"))
effect.set_editor_property("burst_system", nova_effect.get_editor_property("burst_system"))
effect.set_editor_property("cast_sounds", [])
effect.set_editor_property("impact_sounds", [sound])
effect.set_editor_property("placed_with_click", True)
hands = effect.get_editor_property("hands")
hands.set_editor_property("arm_mesh", arm)
hands.set_editor_property("pair_count", 3)  # Designer 2026-11-10, W2-GP-27.
hands.set_editor_property("arm_scale", 1.25)  # The designer's Meshy arm: the claws reach the knees, as on the concept.
hands.set_editor_property("arm_distance", 45.0)
hands.set_editor_property("arm_lean", 12.0)
hands.set_editor_property("buried_depth", 85.0)
effect.set_editor_property("hands", hands)
save(effect)

icon = run_import(os.path.join(REPO, "Art", "UI", "SpellIcons", "T_Icon_Grasp.png"), "/Game/DarkTouch/UI/SpellIcons", "T_Icon_Grasp")
icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
icon.set_editor_property("never_stream", True)
save(icon)

spell = data_asset("DA_Spell_Grasp", unreal.SpellDefinition)
spell.set_editor_property("display_name", unreal.Text("Grasp"))
spell.set_editor_property("cast_time", CAST_TIME)
spell.set_editor_property("cooldown", COOLDOWN)
spell.set_editor_property("castable_while_moving", False)
spell.set_editor_property("effect", effect)
spell.set_editor_property("icon", icon)
save(spell)

bar = unreal.load_asset(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
while len(slots) <= KEY_5_SLOT:
    slots.append(None)
if slots[KEY_5_SLOT] is not None and slots[KEY_5_SLOT] != spell:
    raise RuntimeError("PY_FAIL key 5 already holds " + slots[KEY_5_SLOT].get_name())
slots[KEY_5_SLOT] = spell
bar.set_editor_property("slots", slots)
save(bar)

box = arm.get_bounding_box()
unreal.log("PY_DONE Grasp assets: arm triangles %d bounds %s %s" % (arm.get_num_triangles(0), box.min, box.max))
