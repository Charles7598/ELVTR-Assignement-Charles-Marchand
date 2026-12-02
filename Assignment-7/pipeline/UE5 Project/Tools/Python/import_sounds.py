"""Imports every audio file (mp3, wav, ogg, flac) of a folder, subfolders included, as SoundWave assets.
Asset names: SW_ + the file name with spaces, dashes and symbols turned into underscores; each subfolder
becomes a content subfolder (same cleaning). Existing assets are re-imported in place.
Editor tooling only.
usage: run_ue_python.ps1 -Script import_sounds.py -ScriptArgs "<source dir> <content dir>"   (editor closed)"""
import sys, os, re
import unreal

src, dest = sys.argv[1], sys.argv[2].rstrip("/")
EXT = (".mp3", ".wav", ".ogg", ".flac")


def clean(name):
    name = re.sub(r"[^A-Za-z0-9]+", "_", name).strip("_")
    return name or "Sound"


tasks = []
for folder, _, files in os.walk(src):
    rel = os.path.relpath(folder, src)
    sub = "" if rel == "." else "/" + "/".join(clean(p) for p in rel.split(os.sep))
    for f in sorted(files):
        if not f.lower().endswith(EXT):
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(folder, f))
        task.set_editor_property("destination_path", dest + sub)
        task.set_editor_property("destination_name", "SW_" + clean(os.path.splitext(f)[0]))
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
missing = [t.get_editor_property("filename") for t in tasks if not t.get_editor_property("imported_object_paths")]
unreal.log("PY_IMPORT %d/%d sounds imported into %s" % (len(tasks) - len(missing), len(tasks), dest))
for m in missing:
    unreal.log_error("PY_IMPORT failed: " + m)
