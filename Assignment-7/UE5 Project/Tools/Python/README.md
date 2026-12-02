# Tools/Python : editor tooling for animations (no gameplay logic)

Python Editor Script Plugin (`PythonScriptPlugin`, enabled in DarkTouch.uproject). These scripts only import,
cut, retarget and check animation assets. Never put a game rule in Python.

Run headless (works with the editor open or closed):

    powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script <script.py> [-ScriptArgs "a b"] [-Project <other.uproject>] [-ExtraArgs "-EnablePlugins=PythonScriptPlugin"]

The log is %TEMP%\uepy_<script>.log; scripts print lines starting with `PY_`. In Git Bash set `MSYS_NO_PATHCONV=1`
(or use PowerShell) or `/Game/...` arguments get mangled into Windows paths.

| Script | Does |
| --- | --- |
| dt_anim_lib.py | Shared helpers: FBX animation import (legacy importer, frame snapping), cut a clip, lock horizontal drift, IK Rig + Retargeter creation |
| import_rokoko.py | Rokoko UE5Manny FBX -> /Game/DarkTouch/Animation/Source/Rokoko (onto SK_Mannequin) |
| analyze_motion.py | Samples hands/pelvis per frame (to find cut points); writes %TEMP%\motion_*.json |
| cut_rokoko.py | Cuts A_Player_Cast_OneHand_* from the Rokoko compilations (time ranges are in the script) |
| gasp_select.py, gasp_deps.py, gasp_deps2.py | Run inside the GASP project: select clips by exact name, list dependencies (never migrate the whole closure: ~1 GB) |
| retarget_gasp.py | GASP UEFN -> DarkTouch Manny (RTG), renames to A_Player_*; needs the staged files, see the doc |
| clean_notifies.py | Removes the GASP Foley notifies (they point to GASP Blueprints that are not in this project) |
| tidy_gasp_staging.py | Moves reusable rigs under /Game/DarkTouch/Animation/Retargeting and deletes the GASP-path staging copies |
| import_mixamo.py, make_retargeter.py, retarget_mixamo.py | Mixamo flow, needs ONE "With Skin" Mixamo FBX first (see animations doc) |
| verify_anims.py | Per clip: skeleton, length, root-motion drift and horizontal speed |
| deps_report.py | Hard dependencies leaving a folder (must only be SK_Mannequin) |
| make_player_animset.py | Fills DA_PlayerAnimSet (clip per state, native speeds, blends), creates the thin ABP_DTPlayer (parent LayeredCharacterAnimInstance) and sets it on BP_DTPlayerCharacter. Data only, the rules are C++ |
| make_deathbolt_assets.py | Deathbolt look: imports SM_Deathbolt + T_Deathbolt_Veins (from Tools/Blender/vfx/make_deathbolt.py), builds M_Deathbolt / MI_Deathbolt, assigns them on BP_DTProjectile (editor closed) |
| import_deathbolt_sfx.py | Imports the placeholder impact sound SFX_Deathbolt_Impact (from Tools/Blender/vfx/make_deathbolt_sfx.py) |

Licences: Rokoko free pack = commercial use allowed; GASP = Epic licence, Unreal Engine only (do not reuse outside UE);
Mixamo = free for games, raw FBX must not be redistributed (SourceArt/ is git-ignored on purpose).
