"""Hero test bench (designer rule, 2026-11-02: test a rig on several animations before any hand-over). Editor tooling only.
Retargets the bench clips Manny -> Hero with RTG_Manny_to_Hero into /Game/DarkTouch/Tests/HeroBench (wiped first) and
exports them to FBX (Hero skeleton) for the Blender close-up renders (Tools/Blender/hero_v3/bench.py).
usage: run_ue_python.ps1 -Script hero_bench_retarget.py -ScriptArgs "<out_dir>"   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

out_dir = sys.argv[1]
os.makedirs(out_dir, exist_ok=True)
EAL = unreal.EditorAssetLibrary
A = "/Game/Characters/Mannequins/Anims/Unarmed/"
P = "/Game/DarkTouch/Animation/Player/"
BENCH_ALL = [A + "MM_Idle", A + "Jog/MF_Unarmed_Jog_Fwd", A + "Jump/MM_Jump", A + "Jump/MM_Fall_Loop", A + "Jump/MM_Land",
         P + "A_Player_Cast_OneHand_Attack_01", P + "A_Player_Cast_OneHand_Release_Attack01",
         P + "A_Player_HitReact_Small_Front", P + "A_Player_Stun"]
ONLY = sys.argv[2].split(",") if len(sys.argv) > 2 else None
BENCH = [p for p in BENCH_ALL if not ONLY or p.split("/")[-1] in ONLY]
DST = "/Game/DarkTouch/Tests/HeroBench"
if EAL.does_directory_exist(DST):
    EAL.delete_directory(DST)
L.ensure_dir(DST)

rtg = L.load_asset("/Game/DarkTouch/Characters/Hero/RTG_Manny_to_Hero")
src_mesh = L.load_asset(L.MANNY_MESH)
dst_mesh = L.load_asset("/Game/DarkTouch/Characters/Hero/SKM_Hero_AR")
reg = unreal.AssetRegistryHelpers.get_asset_registry()
datas = []
for p in BENCH:
    d = reg.get_asset_by_object_path(p + "." + p.split("/")[-1])
    if not d.is_valid():
        raise RuntimeError("missing " + p)
    datas.append(d)
made = unreal.IKRetargetBatchOperation.duplicate_and_retarget(datas, src_mesh, dst_mesh, rtg, suffix="_Hero", target_path=DST, use_source_path=False, include_referenced_assets=False, overwrite_existing_files=True)
paths = []
for d in made:
    src = str(d.package_name)
    if not src.endswith("_Hero"):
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
