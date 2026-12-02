"""The main menu between runs (designer, 2026-11-30, concept "Smoke Throne", Agentic Documentation/images/
main-menu-concepts.webp, top left). Editor tooling only, safe to run twice. Builds:
- T_MainMenu2D: the 2D version's backdrop (make_main_menu_2d.ps1 makes the PNG from the concept);
- M_MenuSmoke: unlit backdrop: two layers of slow drifting noise, near-black to dark teal, a cyan haze behind the hero;
- DA_MainMenu (UDTMainMenuConfig): run level L_Graybox, the 2D backdrop;
- BP_DTMainMenuGameMode (ADTMainMenuGameMode, Config = DA_MainMenu);
- L_MainMenu: the smoke backdrop, the hero (ADTMenuHero, the player's look, idle) on the right of the camera's view,
  a camera (auto-activated for player 0), a dim warm key light, a cyan rim light behind the hero, fixed exposure.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

UI_DIR = "/Game/DarkTouch/UI/MainMenu"
DATA = "/Game/DarkTouch/Data"
BP_DIR = "/Game/DarkTouch/Blueprints"
LEVEL = "/Game/DarkTouch/Maps/L_MainMenu"
RUN_LEVEL = "/Game/DarkTouch/Maps/L_Graybox"
PROJECT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
PNG = os.path.join(PROJECT, "SourceArt", "UI", "MainMenu", "T_MainMenu2D.png")

# The framing (cm, degrees). The camera looks along +X; +Y is the right of the screen.
CAMERA_LOC = unreal.Vector(0, 0, 128)
CAMERA_ROT = unreal.Rotator(pitch=-2, yaw=0, roll=0)   # unreal.Rotator's positional order is roll, pitch, yaw: always by name
CAMERA_FOV = 40.0
HERO_LOC = unreal.Vector(360, 25, 0)            # right of centre (designer, 2026-11-30: closer to the menu), knees to head in frame
HERO_YAW = 205.0                                # facing the camera, turned a little toward the menu
BACKDROP_X = 1400.0
EXPOSURE_BIAS = 0.0
KEY_INTENSITY, RIM_LUMENS, ARM_LUMENS = 45.0, 150.0, 25.0   # key: candela (warm, shows the brown leather and gold); rim and arm: lumens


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


for d in (UI_DIR,):
    if not EAL.does_directory_exist(d):
        EAL.make_directory(d)

# --- The 2D backdrop ---
task = unreal.AssetImportTask()
task.set_editor_property("filename", PNG.replace("\\", "/"))
task.set_editor_property("destination_path", UI_DIR)
task.set_editor_property("destination_name", "T_MainMenu2D")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
backdrop = load(UI_DIR + "/T_MainMenu2D")
backdrop.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
backdrop.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
backdrop.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
save(backdrop)

# --- The fonts (designer, 2026-11-30: Cinzel, SIL Open Font License, UE5 Project/Fonts/Cinzel) ---
FONT_DIR = "/Game/DarkTouch/UI/Fonts"
FONT_SRC = os.path.join(PROJECT, "Fonts", "Cinzel")
if not EAL.does_directory_exist(FONT_DIR):
    EAL.make_directory(FONT_DIR)
faces = {}
for style in ("Regular", "Bold"):
    name = "FF_Cinzel_" + style
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(FONT_SRC, "Cinzel-%s.ttf" % style).replace("\\", "/"))
    task.set_editor_property("destination_path", FONT_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    TOOLS.import_asset_tasks([task])
    face = load(FONT_DIR + "/" + name)
    face.set_editor_property("loading_policy", unreal.FontLoadingPolicy.INLINE)   # packed in the asset: works cooked
    save(face)
    faces[style] = face

# --- The smoke material ---
path = UI_DIR + "/M_MenuSmoke"
if EAL.does_asset_exist(path):
    mat = load(path)
    MEL.delete_all_material_expressions(mat)
else:
    mat = TOOLS.create_asset("M_MenuSmoke", UI_DIR, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)


def node(cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def vector(name, value, x, y):
    n = node(unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def op(cls, a, b, x, y, a_out="", b_out=""):
    n = node(cls, x, y)
    MEL.connect_material_expressions(a, a_out, n, "A")
    MEL.connect_material_expressions(b, b_out, n, "B")
    return n


world = node(unreal.MaterialExpressionWorldPosition, -1800, 0)
time = node(unreal.MaterialExpressionTime, -1800, 200)


def noise_layer(speed_name, speed, scale, y):
    """Noise of the world position drifting at speed (cm/s)."""
    drift = op(unreal.MaterialExpressionMultiply, time, vector(speed_name, speed, -1600, y + 100), -1400, y)
    pos = op(unreal.MaterialExpressionAdd, world, drift, -1200, y)
    n = node(unreal.MaterialExpressionNoise, -1000, y)
    n.set_editor_property("scale", scale)
    n.set_editor_property("levels", 5)
    n.set_editor_property("turbulence", True)
    n.set_editor_property("output_min", 0.0)
    n.set_editor_property("output_max", 1.0)
    n.set_editor_property("quality", 1)
    MEL.connect_material_expressions(pos, "", n, "Position")
    return n


slow = noise_layer("DriftSlow", unreal.LinearColor(0, 9, 5, 0), 0.0016, 0)
fast = noise_layer("DriftFast", unreal.LinearColor(0, -16, 11, 0), 0.0035, 400)
mix = op(unreal.MaterialExpressionMultiply, slow, fast, -800, 200)
shaped = node(unreal.MaterialExpressionPower, -600, 200)
MEL.connect_material_expressions(mix, "", shaped, "Base")
shaped.set_editor_property("const_exponent", 1.4)
gain = op(unreal.MaterialExpressionMultiply, shaped, scalar("SmokeGain", 2.2, -800, 400), -400, 200)
mask = node(unreal.MaterialExpressionSaturate, -250, 200)
MEL.connect_material_expressions(gain, "", mask, "")

lerp = node(unreal.MaterialExpressionLinearInterpolate, -100, 0)
MEL.connect_material_expressions(vector("Ink", unreal.LinearColor(0.002, 0.003, 0.0035, 1), -400, -200), "", lerp, "A")
MEL.connect_material_expressions(vector("Smoke", unreal.LinearColor(0.008, 0.017, 0.019, 1), -400, -50), "", lerp, "B")
MEL.connect_material_expressions(mask, "", lerp, "Alpha")

# The cyan haze behind the hero: a soft disc around GlowCenter, stronger where the smoke is thick.
dist = node(unreal.MaterialExpressionDistance, -1000, 800)
MEL.connect_material_expressions(world, "", dist, "A")
MEL.connect_material_expressions(vector("GlowCenter", unreal.LinearColor(BACKDROP_X, 150, 160, 0), -1200, 900), "", dist, "B")
falloff = op(unreal.MaterialExpressionDivide, dist, scalar("GlowRadius", 900.0, -1000, 1000), -800, 800)
inv = node(unreal.MaterialExpressionOneMinus, -650, 800)
MEL.connect_material_expressions(falloff, "", inv, "")
inv_sat = node(unreal.MaterialExpressionSaturate, -500, 800)
MEL.connect_material_expressions(inv, "", inv_sat, "")
soft = op(unreal.MaterialExpressionMultiply, inv_sat, inv_sat, -350, 800)
haze = op(unreal.MaterialExpressionMultiply, soft, op(unreal.MaterialExpressionAdd, mask, scalar("HazeFloor", 0.25, -500, 1000), -350, 950), -200, 850)
glow = op(unreal.MaterialExpressionMultiply, haze, vector("GlowColor", unreal.LinearColor(0.006, 0.05, 0.045, 1), -400, 1100), -50, 900)
color = op(unreal.MaterialExpressionAdd, lerp, glow, 100, 300)
final = op(unreal.MaterialExpressionMultiply, color, scalar("Brightness", 0.8, -100, 500), 250, 300)
MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(mat)
save(mat)

# --- The config and the game mode ---
config_path = DATA + "/DA_MainMenu"
if EAL.does_asset_exist(config_path):
    config = load(config_path)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.DTMainMenuConfig)
    config = TOOLS.create_asset("DA_MainMenu", DATA, unreal.DTMainMenuConfig, factory)
config.set_editor_property("run_level", load(RUN_LEVEL))
config.set_editor_property("backdrop2d", backdrop)
config.set_editor_property("title_font", faces["Bold"])
config.set_editor_property("text_font", faces["Regular"])
save(config)

mode_path = BP_DIR + "/BP_DTMainMenuGameMode"
if EAL.does_asset_exist(mode_path):
    mode_bp = load(mode_path)
else:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.DTMainMenuGameMode)
    mode_bp = TOOLS.create_asset("BP_DTMainMenuGameMode", BP_DIR, unreal.Blueprint, factory)
mode_class = unreal.EditorAssetLibrary.load_blueprint_class(mode_path)
unreal.get_default_object(mode_class).set_editor_property("config", config)
unreal.BlueprintEditorLibrary.compile_blueprint(mode_bp)
save(mode_bp)

# --- The level ---
if EAL.does_asset_exist(LEVEL):
    # Rebuilt in place (deleting the map the game starts on fails): every actor goes, then everything is placed again.
    if not les.load_level(LEVEL):
        fail("could not load " + LEVEL)
    for actor in eas.get_all_level_actors():
        # Keep the world settings and the level's default brush (a volume is a brush too: it goes).
        if isinstance(actor, unreal.WorldSettings) or (isinstance(actor, unreal.Brush) and not isinstance(actor, unreal.Volume)):
            continue
        eas.destroy_actor(actor)
elif not les.new_level(LEVEL):
    fail("could not create " + LEVEL)

back = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(BACKDROP_X, 0, 160), unreal.Rotator(pitch=90, yaw=0, roll=0))
back.set_actor_label("SmokeBackdrop")
back.static_mesh_component.set_static_mesh(load("/Engine/BasicShapes/Plane"))
back.static_mesh_component.set_material(0, mat)
back.static_mesh_component.set_editor_property("cast_shadow", False)
back.set_actor_scale3d(unreal.Vector(30, 50, 1))

hero = eas.spawn_actor_from_class(unreal.DTMenuHero, HERO_LOC, unreal.Rotator(pitch=0, yaw=HERO_YAW, roll=0))
hero.set_actor_label("MenuHero")
hero.set_editor_property("hero_class", unreal.EditorAssetLibrary.load_blueprint_class(BP_DIR + "/BP_DTPlayerCharacter"))
hero.set_editor_property("idle_animation", load("/Game/DarkTouch/Animation/Player/Locomotion/A_Player_Idle"))

cam = eas.spawn_actor_from_class(unreal.CameraActor, CAMERA_LOC, CAMERA_ROT)
cam.set_actor_label("MenuCamera")
cam.set_editor_property("auto_activate_for_player", unreal.AutoReceiveInput.PLAYER0)
cam.camera_component.set_editor_property("field_of_view", CAMERA_FOV)
cam.camera_component.set_editor_property("constrain_aspect_ratio", False)

key = eas.spawn_actor_from_class(unreal.SpotLight, unreal.Vector(120, -260, 300), unreal.Rotator(pitch=-35, yaw=40, roll=0))
key.set_actor_label("KeyLight")
key.light_component.set_intensity(KEY_INTENSITY)
key.light_component.set_light_color(unreal.LinearColor(1.0, 0.78, 0.55, 1))
key.light_component.set_editor_property("outer_cone_angle", 35.0)
key.light_component.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)

rim = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(HERO_LOC.x + 160, HERO_LOC.y + 60, 170))
rim.set_actor_label("CyanRim")
rim.light_component.set_light_color(unreal.LinearColor(0.25, 1.0, 0.9, 1))
rim.light_component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
rim.light_component.set_intensity(RIM_LUMENS)
rim.light_component.set_editor_property("attenuation_radius", 600.0)

arm = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(HERO_LOC.x - 60, HERO_LOC.y - 60, 120))
arm.set_actor_label("ArmGlow")
arm.light_component.set_light_color(unreal.LinearColor(0.2, 1.0, 0.85, 1))
arm.light_component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
arm.light_component.set_intensity(ARM_LUMENS)
arm.light_component.set_editor_property("attenuation_radius", 250.0)

pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
pp.set_actor_label("FixedExposure")
pp.set_editor_property("unbound", True)
s = pp.get_editor_property("settings")
s.set_editor_property("override_auto_exposure_method", True)
s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_bias", True)
s.set_editor_property("auto_exposure_bias", EXPOSURE_BIAS)
s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
s.set_editor_property("override_vignette_intensity", True)
s.set_editor_property("vignette_intensity", 0.6)
pp.set_editor_property("settings", s)

world_settings = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings()
world_settings.set_editor_property("default_game_mode", mode_class)

les.save_current_level()
unreal.log("PY_ MAIN MENU: level %s, hero %s, config %s" % (LEVEL, hero.get_editor_property("hero_class"), config.get_name()))
unreal.log("PY_DONE make_main_menu_assets")
