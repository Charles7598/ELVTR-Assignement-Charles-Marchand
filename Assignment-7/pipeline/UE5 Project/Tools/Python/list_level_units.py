"""Lists the units of L_Graybox (enemies, dummies, player start) with their label, class, folder and location.
Read-only. Run headless: powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script list_level_units.py"""
import unreal

MAP = "/Game/DarkTouch/Maps/L_Graybox"
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
unreal.EditorLoadingAndSavingUtils.load_map(MAP)
for actor in EAS.get_all_level_actors():
    cls = actor.get_class().get_name()
    if "DTEnemy" in cls or "Dummy" in cls or "PlayerStart" in cls:
        loc = actor.get_actor_location()
        rank = ""
        try:
            rank = str(actor.get_editor_property("Rank"))
        except Exception:
            pass
        unreal.log("PY_UNIT %s | %s | %s | %.0f %.0f %.0f | yaw %.0f | %s" % (
            actor.get_actor_label(), cls, actor.get_folder_path(), loc.x, loc.y, loc.z, actor.get_actor_rotation().yaw, rank))
