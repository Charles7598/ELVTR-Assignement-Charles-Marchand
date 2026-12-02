"""The VFX lab scene opened by the VFX Tweaker (designer, 2026-11-03: "a special level scene where I see the niagara
playing in a loop"). Editor tooling only. Builds /Game/DarkTouch/Maps/L_VfxLab: dark background (no sky), a dark
floor, a soft key light, a weak sky light, and a fixed exposure so glowing effects read the same every time.
Rebuilds the level if it exists (it holds nothing else).
usage: run_ue_python.ps1 -Script make_vfx_lab.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

LEVEL = "/Game/DarkTouch/Maps/L_VfxLab"
MI_FLOOR = "/Game/DarkTouch/VFX/Lab/MI_VfxLab_Floor"
FLOOR_COLOR = unreal.LinearColor(0.02, 0.022, 0.025, 1.0)
EXPOSURE_EV100 = 7.0      # fixed: no eye adaptation while tweaking
KEY_LUX, SKY_INTENSITY = 6.0, 1.0   # the character must read clearly against the dark background
EAL = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

# floor material: the engine's basic shape material, tinted dark
if not EAL.does_directory_exist("/Game/DarkTouch/VFX/Lab"):
    EAL.make_directory("/Game/DarkTouch/VFX/Lab")
if EAL.does_asset_exist(MI_FLOOR):
    EAL.delete_asset(MI_FLOOR)
mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    "MI_VfxLab_Floor", "/Game/DarkTouch/VFX/Lab", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
mi.set_editor_property("parent", unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial"))
unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, "Color", FLOOR_COLOR)
EAL.save_loaded_asset(mi, False)

if EAL.does_asset_exist(LEVEL):
    EAL.delete_asset(LEVEL)
if not les.new_level(LEVEL):
    raise RuntimeError("could not create " + LEVEL)

floor = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
floor.set_actor_label("Floor")
floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
floor.static_mesh_component.set_material(0, mi)
floor.set_actor_scale3d(unreal.Vector(40, 40, 1))

key = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(-35, -40, 0))   # from the camera side (front-right of the character)
key.set_actor_label("KeyLight")
key.light_component.set_intensity(KEY_LUX)

sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 300))
sky.set_actor_label("SkyLight")
sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.light_component.set_intensity(SKY_INTENSITY)

pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
pp.set_actor_label("FixedExposure")
pp.set_editor_property("unbound", True)
s = pp.get_editor_property("settings")
s.set_editor_property("override_auto_exposure_method", True)
s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_bias", True)
s.set_editor_property("auto_exposure_bias", EXPOSURE_EV100 - 7.0)
s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
pp.set_editor_property("settings", s)

les.save_current_level()
L.log("LAB saved %s: floor, key light %.1f lux, sky light %.2f, fixed exposure" % (LEVEL, KEY_LUX, SKY_INTENSITY))
