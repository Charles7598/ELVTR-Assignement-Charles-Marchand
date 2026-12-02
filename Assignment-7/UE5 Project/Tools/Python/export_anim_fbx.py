"""Exports AnimSequences to FBX (skeleton + animation), e.g. to check a pose on a mesh in Blender. Editor tooling only.
usage: run_ue_python.ps1 -Script export_anim_fbx.py -ScriptArgs "<out_dir> <anim path> [<anim path> ...]" """
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

out_dir, paths = sys.argv[1], sys.argv[2:]
os.makedirs(out_dir, exist_ok=True)
for path in paths:
    anim = L.load_asset(path)
    if anim is None:
        continue
    task = unreal.AssetExportTask()
    task.set_editor_property("object", anim)
    task.set_editor_property("filename", os.path.join(out_dir, path.split("/")[-1] + ".fbx"))
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("exporter", unreal.AnimSequenceExporterFBX())
    ok = unreal.Exporter.run_asset_export_task(task)
    L.log("EXPORT %s ok=%s" % (path, ok))
