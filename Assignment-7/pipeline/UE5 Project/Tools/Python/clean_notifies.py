"""Remove all notify events (and their tracks) from AnimSequences in folders: usage clean_notifies.py <folder>... Editor tooling only."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
lib = unreal.AnimationLibrary
for folder in sys.argv[1:]:
    for ad in ar.get_assets_by_path(folder, recursive=True):
        if str(ad.asset_class_path.asset_name) != "AnimSequence": continue
        a = ad.get_asset()
        before = len(lib.get_animation_notify_events(a))
        if before:
            lib.remove_all_animation_notify_tracks(a)
            unreal.EditorAssetLibrary.save_loaded_asset(a)
        L.log("NOTIF %s %d -> %d" % (ad.asset_name, before, len(lib.get_animation_notify_events(a))))
