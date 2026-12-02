"""Names and grades of the units (canon "Names and grades", designer, 2026-11-11: the corpse widget shows them).
Editor tooling only, safe to run twice.
- DT_MobNames: the 200 names of Agentic Documentation/data/mob-names.csv (row struct FDTMobNameRow)
- DA_StatGrades_Tier1: Vitality, Attack, Speed; tier 1 odds from the Rank Odds board (S 5, A 60, B 35); S 1.25, A 1, B 0.75
- DA_Enemy_Guard: Names and Grades
- DA_SpellEffect_Raise: +-10 Spirit per S or B grade, and the price line shown on the corpse widget
usage: run_ue_python.ps1 -Script make_unit_identity_assets.py   (editor closed, after the C++ build)"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
DATA = "/Game/DarkTouch/Data"
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
CSV = os.path.join(REPO, "Agentic Documentation", "data", "mob-names.csv").replace("\\", "/")


def fail(msg):
    raise RuntimeError("PY_FAIL " + msg)


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        fail("could not save " + asset.get_name())


# --- Names: a data table imported from the CSV ---
row_struct = unreal.load_object(None, "/Script/DarkTouch.DTMobNameRow")
if row_struct is None:
    fail("FDTMobNameRow not found (build the C++ first)")
factory = unreal.CSVImportFactory()
settings = factory.get_editor_property("automated_import_settings")
settings.set_editor_property("import_row_struct", row_struct)
settings.set_editor_property("import_type", unreal.CSVImportType.ECSV_DATA_TABLE)
factory.set_editor_property("automated_import_settings", settings)
task = unreal.AssetImportTask()
task.set_editor_property("filename", CSV)
task.set_editor_property("destination_path", DATA)
task.set_editor_property("destination_name", "DT_MobNames")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
task.set_editor_property("factory", factory)
TOOLS.import_asset_tasks([task])
names = unreal.load_asset(DATA + "/DT_MobNames")
if names is None:
    fail("DT_MobNames not imported from " + CSV)
rows = unreal.DataTableFunctionLibrary.get_data_table_row_names(names)
if len(rows) != 200:
    fail("DT_MobNames has %d rows, expected 200" % len(rows))
save(names)

# --- Grades ---
path = DATA + "/DA_StatGrades_Tier1"
if EAL.does_asset_exist(path):
    grades = unreal.load_asset(path)
else:
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", unreal.StatGradesConfig)
    grades = TOOLS.create_asset("DA_StatGrades_Tier1", DATA, unreal.StatGradesConfig, f)
stats = []
for stat_id, label in (("Vitality", "Vitalité"), ("Attack", "Attaque"), ("Speed", "Vitesse")):
    s = unreal.GradedStat()
    s.set_editor_property("id", stat_id)
    s.set_editor_property("display_name", unreal.Text(label))
    stats.append(s)
grades.set_editor_property("stats", stats)
odds = unreal.StatGradeOdds()
odds.set_editor_property("s", 5.0)   # Rank Odds board, tier 1: gradeS 5, gradeA 60, gradeB 35
odds.set_editor_property("a", 60.0)
odds.set_editor_property("b", 35.0)
grades.set_editor_property("odds", odds)
scale = unreal.StatGradeScale()
scale.set_editor_property("s", 1.25)
scale.set_editor_property("a", 1.0)
scale.set_editor_property("b", 0.75)
grades.set_editor_property("scale", scale)
save(grades)

# --- The Guard ---
guard = unreal.load_asset(DATA + "/DA_Enemy_Guard")
guard.set_editor_property("names", names)
guard.set_editor_property("grades", grades)
save(guard)

# --- Raise prices by grade ---
raise_fx = unreal.load_asset(DATA + "/DA_SpellEffect_Raise")
raise_fx.set_editor_property("grade_cost_step", 10)
raise_fx.set_editor_property("cost_line_text", unreal.Text("Raise : {Cost} Spirit"))
save(raise_fx)

unreal.log("PY_ IDENTITY names %d, grades %s, guard %s" % (len(rows), grades.get_name(), guard.get_name()))
unreal.log("PY_DONE make_unit_identity_assets")
