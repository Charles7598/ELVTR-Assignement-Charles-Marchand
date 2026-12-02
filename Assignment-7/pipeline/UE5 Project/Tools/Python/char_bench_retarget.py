"""Character test bench (generic version of guard_bench_retarget.py, Rogue 2026-11-12). Was: Guard test bench (designer rule, 2026-11-02: test a rig on several animations before any hand-over). Editor tooling only.
Retargets the clips the Guard plays (idle, jog, attack, the 4 deaths) Manny -> Guard with RTG_Manny_to_Guard into
/Game/DarkTouch/Tests/GuardBench (wiped first) and exports them to FBX (Guard skeleton) for the Blender close-up renders
(Tools/Blender/hero_v3/bench.py). usage: run_ue_python.ps1 -Script guard_bench_retarget.py -ScriptArgs "<Name> <out_dir> [clips]"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

NAME = sys.argv[1]
out_dir = sys.argv[2]
os.makedirs(out_dir, exist_ok=True)
EAL = unreal.EditorAssetLibrary
A = "/Game/Characters/Mannequins/Anims/Unarmed/"
D = "/Game/Characters/Mannequins/Anims/Death/"
BENCH_ALL = [A + "MM_Idle", A + "Jog/MF_Unarmed_Jog_Fwd", A + "Attack/MM_Attack_01",
         D + "MM_Death_Front_01", D + "MM_Death_Back_01", D + "MM_Death_Left_01", D + "MM_Death_Right_01"]
ONLY = sys.argv[3].split(",") if len(sys.argv) > 3 else None
BENCH = [p for p in BENCH_ALL if not ONLY or p.split("/")[-1] in ONLY]
if ONLY and all(o.startswith("/Game/") for o in ONLY):
    BENCH = ONLY  # Full asset paths: any Manny clip (e.g. the Rogue's double strike).
DST = "/Game/DarkTouch/Tests/%sBench" % NAME
if EAL.does_directory_exist(DST):
    EAL.delete_directory(DST)
L.ensure_dir(DST)

rtg = L.load_asset("/Game/DarkTouch/Characters/%s/RTG_Manny_to_%s" % (NAME, NAME))
src_mesh = L.load_asset(L.MANNY_MESH)
dst_mesh = L.load_asset("/Game/DarkTouch/Characters/%s/SKM_%s_AR" % (NAME, NAME))
reg = unreal.AssetRegistryHelpers.get_asset_registry()
datas = []
for p in BENCH:
    d = reg.get_asset_by_object_path(p + "." + p.split("/")[-1])
    if not d.is_valid():
        raise RuntimeError("missing " + p)
    datas.append(d)
made = unreal.IKRetargetBatchOperation.duplicate_and_retarget(datas, src_mesh, dst_mesh, rtg, suffix="_" + NAME, target_path=DST, use_source_path=False, include_referenced_assets=False, overwrite_existing_files=True)
paths = []
for d in made:
    src = str(d.package_name)
    if not src.endswith("_" + NAME):
        continue
    paths.append(src)
L.log("BENCH retargeted %d: %s" % (len(paths), paths))
for path in paths:
    anim = L.load_asset(path)
    EAL.save_loaded_asset(anim, False)
    task = unreal.AssetExportTask()
    task.set_editor_property("object", anim)
    task.set_editor_property("filename", os.path.join(out_dir, path.split("/")[-1] + ".fbx"))
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("exporter", unreal.AnimSequenceExporterFBX())
    L.log("BENCH export %s ok=%s len %.2f" % (path, unreal.Exporter.run_asset_export_task(task), anim.get_play_length()))
