"""Run inside the GASP project (headless). Lists the M_Neutral clips we need and their hard-dependency closure.
Editor tooling only."""
import re, unreal
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
root = "/Game/Characters/UEFN_Mannequin/Animations"
allseq = [a for a in ar.get_assets_by_path(root, recursive=True) if str(a.asset_class_path.asset_name) == "AnimSequence"]
names = sorted(str(a.asset_name) for a in allseq)
unreal.log("PY_COUNT AnimSequence=%d" % len(names))
pat = re.compile(r"^M_Neutral_(Stand_Idle_Loop|Run_Loop_(F|B|LL|LR|RL|RR|FL|FR|BL|BR)|Run_Pivot_F_B_(Lfoot|Rfoot)|Run_Turn_(L|R)_180_(Lfoot|Rfoot)|Stand_Turn_(090|180)_(L|R)|Jump_F_Start_(Stand|Run)_(Lfoot|Rfoot)|Jump_F_Off_Run_(Lfoot|Rfoot)|Jump_Loop_Fall|Jump_F_Land_(Stand|Run)_Light_(Lfoot|Rfoot)|Run_Start_F_(Lfoot|Rfoot)|Run_Stop_F_(Lfoot|Rfoot))$")
sel = [n for n in names if pat.match(n)]
for n in sel: unreal.log("PY_SEL " + n)
unreal.log("PY_SELCOUNT %d" % len(sel))
# near-miss names to help verify
for n in names:
    if n.startswith("M_Neutral_Run_") and not pat.match(n) and ("Pivot" in n or "180" in n or "Loop" in n): unreal.log("PY_OTHER " + n)
