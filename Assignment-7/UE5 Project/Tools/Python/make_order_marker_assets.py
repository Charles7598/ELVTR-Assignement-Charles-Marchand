"""Army order markers, first version (designer, 2026-11-19, W2-UI-12, from the concept). Editor tooling only, safe to
run twice. Imports the ring patterns (make_order_marker_textures.ps1) and the meshes (Tools/Blender/vfx/
make_order_markers.py) into /Game/DarkTouch/VFX/OrderMarkers, builds:
- M_OrderDecal: deferred decal, unlit translucent: Pattern (R) x Color x Intensity, opacity Pattern x Opacity;
- M_OrderGlow: unlit translucent two-sided glow: Color x Intensity x vertex colour R, opacity Opacity x vertex R;
- MI_OrderGold: M_OrderGlow in old gold (the banner tip);
then DA_OrderMarkerStyle (UDTOrderMarkerStyle) and sets it on DA_PlayerConfig (OrderMarkers).
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/DarkTouch/VFX/OrderMarkers"
DATA = "/Game/DarkTouch/Data"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(PROJECT, "SourceArt", "VFX", "OrderMarkers")
GOLD = unreal.LinearColor(0.75, 0.46, 0.07, 1.0)   # #E0B44A, linear
PATTERNS = ("Aim", "Move", "Attack", "Protect", "Corpse")
MESHES = ("SM_OrderBanner", "SM_OrderBlade", "SM_OrderChevron", "SM_OrderPillar", "SM_OrderDot")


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


def run_import(filename, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename.replace("\\", "/"))
    task.set_editor_property("destination_path", DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    return load(DIR + "/" + name)


# --- Ring patterns ---
patterns = {}
for name in PATTERNS:
    tex = run_import(os.path.join(SRC, "T_OrderRing_%s.png" % name), "T_OrderRing_" + name)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    save(tex)
    patterns[name] = tex

# --- Meshes ---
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
meshes = {}
for name in MESHES:
    if EAL.does_asset_exist(DIR + "/" + name):
        EAL.delete_asset(DIR + "/" + name)
    meshes[name] = run_import(os.path.join(SRC, name + ".fbx"), name, fbx)


class Graph:
    def __init__(self, name):
        path = DIR + "/" + name
        if EAL.does_asset_exist(path):
            self.mat = load(path)
            MEL.delete_all_material_expressions(self.mat)
        else:
            self.mat = TOOLS.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
        self.mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        self.mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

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

    def mul(self, a, b, x, y, a_out="", b_out=""):
        n = self.node(unreal.MaterialExpressionMultiply, x, y)
        MEL.connect_material_expressions(a, a_out, n, "A")
        MEL.connect_material_expressions(b, b_out, n, "B")
        return n

    def finish(self, emissive, opacity):
        MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        sat = self.node(unreal.MaterialExpressionSaturate, 0, 400)
        MEL.connect_material_expressions(opacity, "", sat, "")
        MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
        MEL.recompile_material(self.mat)
        save(self.mat)
        return self.mat


CYAN = unreal.LinearColor(0.05, 0.745, 0.63, 1.0)

# Decal: the ring pattern, tinted.
g = Graph("M_OrderDecal")
g.mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
tex = g.node(unreal.MaterialExpressionTextureSampleParameter2D, -900, 0)
tex.set_editor_property("parameter_name", "Pattern")
tex.set_editor_property("texture", patterns["Aim"])
tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
glow = g.mul(g.mul(tex, g.scalar("Intensity", 4.0, -900, 250), -600, 100, "R"), g.color("Color", CYAN, -600, -150), -300, 0)
decal = g.finish(glow, g.mul(tex, g.scalar("Opacity", 1.0, -900, 400), -300, 400, "R"))

# Glow meshes: tinted by vertex colour R.
g = Graph("M_OrderGlow")
g.mat.set_editor_property("two_sided", True)
g.mat.set_editor_property("used_with_instanced_static_meshes", True)   # the dots of the aim line
vcol = g.node(unreal.MaterialExpressionVertexColor, -900, 0)
glow = g.mul(g.mul(vcol, g.scalar("Intensity", 4.0, -900, 250), -600, 100, "R"), g.color("Color", CYAN, -600, -150), -300, 0)
glow_mat = g.finish(glow, g.mul(vcol, g.scalar("Opacity", 1.0, -900, 400), -300, 400, "R"))

gold_path = DIR + "/MI_OrderGold"
gold = load(gold_path) if EAL.does_asset_exist(gold_path) else TOOLS.create_asset("MI_OrderGold", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
gold.set_editor_property("parent", glow_mat)
MEL.set_material_instance_vector_parameter_value(gold, "Color", GOLD)
MEL.update_material_instance(gold)
save(gold)

for name, mesh in meshes.items():
    for index in range(len(mesh.static_materials)):
        mesh.set_material(index, gold if index == 1 else glow_mat)
    save(mesh)

# --- The style ---
style_path = DATA + "/DA_OrderMarkerStyle"
if EAL.does_asset_exist(style_path):
    style = load(style_path)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.DTOrderMarkerStyle)
    style = TOOLS.create_asset("DA_OrderMarkerStyle", DATA, unreal.DTOrderMarkerStyle, factory)
style.set_editor_property("decal_material", decal)
style.set_editor_property("glow_material", glow_mat)
style.set_editor_property("gold_material", gold)
for name in PATTERNS:
    style.set_editor_property(name.lower() + "_pattern", patterns[name])
style.set_editor_property("banner_mesh", meshes["SM_OrderBanner"])
style.set_editor_property("blade_mesh", meshes["SM_OrderBlade"])
style.set_editor_property("chevron_mesh", meshes["SM_OrderChevron"])
style.set_editor_property("pillar_mesh", meshes["SM_OrderPillar"])
style.set_editor_property("dot_mesh", meshes["SM_OrderDot"])
style.set_editor_property("intensity", 1.6)   # higher washes the group colour out to white
save(style)

config = load(DATA + "/DA_PlayerConfig")
config.set_editor_property("order_markers", style)
save(config)
unreal.log("PY_ ORDER markers: %d patterns, %d meshes, banner slots %d" % (len(patterns), len(meshes), len(meshes["SM_OrderBanner"].static_materials)))
unreal.log("PY_DONE make_order_marker_assets")
