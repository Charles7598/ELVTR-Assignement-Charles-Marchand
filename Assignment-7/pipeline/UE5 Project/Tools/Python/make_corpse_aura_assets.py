"""Corpse rank aura assets (designer, 2026-11-11, concept: a faint glow hugging the corpse's outline and thin tongues of
mist curling up from it, in the rank's colour). Editor tooling only. Re-runnable.
  - T_CorpseAura_Wisps: SourceArt/VFX/CorpseAura/T_CorpseAura_Wisps.png (Tools/Blender/vfx/make_corpse_aura_wisps.py),
    2x2 atlas of mist tongues, linear mask
  - M_CorpseAuraRim: overlay drawn over the corpse. Unlit translucent; opacity and glow follow a fresnel (the silhouette)
    so only the outline shows; a thinner, sharper fresnel takes EdgeColor (Ace's silver edge, General's black outline);
    a slow wave climbs the body so the glow breathes; on a raised soldier, TintColor washes the body at TintOpacity
    (the summon palette). Parameters: AuraColor, EdgeColor, Glow, Fade, RimPower, EdgePower, RimOpacity, FlowSpeed,
    TintColor, TintOpacity
  - M_CorpseAuraMist: particle material for the tongues. Unlit translucent (not additive, so Ace's black mist darkens);
    Emissive = particle colour (HDR, the Glow is in it) x tongue; Opacity = tongue x particle alpha x a fade in over
    FadeInPortion of the particle's life and out over FadeOutPortion (no tongue pops in, W2-GP-35)
  - DA_RankStyle: the four rank looks (art direction colours), the two materials (the mist system is made by
    mcp_make_corpse_mist.py), AuraDelay, AuraFadeInTime; BP_DTEnemy_Guard.RankStyle = DA_RankStyle
usage: run_ue_python.ps1 -Script make_corpse_aura_assets.py   (editor closed)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L

PNG = "E:/GitHub/BB/DarkTouch/UE5 Project/SourceArt/VFX/CorpseAura/T_CorpseAura_Wisps.png"
DIR = "/Game/DarkTouch/VFX/CorpseAura"
DATA = "/Game/DarkTouch/Data"
BP = "/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
# Rank looks (art direction): AuraColor, EdgeColor, Glow. Linear colours; PLACEHOLDER intensities, tuned on screen.
LOOKS = {
    "shadow": ((0.45, 1.00, 0.18), (0.45, 1.00, 0.18), 3.0),    # pale green (toward yellow: never the arm's cyan)
    "asset": ((0.55, 0.12, 1.00), (0.55, 0.12, 1.00), 3.0),     # purple
    "ace": ((0.004, 0.004, 0.006), (0.80, 0.82, 0.88), 2.0),    # black, thin silver edge
    "general": ((0.80, 0.015, 0.015), (0.0, 0.0, 0.0), 3.0),    # deep red, black outline
}
L.ensure_dir(DIR)

# --- texture
task = unreal.AssetImportTask()
task.set_editor_property("filename", PNG)
task.set_editor_property("destination_path", DIR)
task.set_editor_property("destination_name", "T_CorpseAura_Wisps")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", False)
TOOLS.import_asset_tasks([task])
tex = unreal.load_asset(DIR + "/T_CorpseAura_Wisps")
if tex is None:
    raise RuntimeError("texture import failed: " + PNG)
tex.set_editor_property("srgb", False)
tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
EAL.save_loaded_asset(tex, False)


def new_material(name):
    path = DIR + "/" + name
    if EAL.does_asset_exist(path):
        mat = unreal.load_asset(path)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = TOOLS.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    return mat


class G:
    """Small node helper bound to one material."""
    def __init__(self, mat):
        self.mat = mat

    def node(self, cls, x, y):
        return MEL.create_material_expression(self.mat, cls, x, y)

    def scalar(self, name, value, x, y):
        n = self.node(unreal.MaterialExpressionScalarParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", value)
        return n

    def vector(self, name, value, x, y):
        n = self.node(unreal.MaterialExpressionVectorParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", unreal.LinearColor(*value, 1.0))
        return n

    def op(self, cls, a, b, x, y, a_out="", b_out=""):
        n = self.node(cls, x, y)
        MEL.connect_material_expressions(a, a_out, n, "A")
        MEL.connect_material_expressions(b, b_out, n, "B")
        return n

    def one(self, cls, a, x, y, a_out=""):
        n = self.node(cls, x, y)
        MEL.connect_material_expressions(a, a_out, n, "")
        return n

    def fresnel(self, power_param, power, x, y):
        f = self.node(unreal.MaterialExpressionFresnel, x, y)
        f.set_editor_property("base_reflect_fraction", 0.0)
        MEL.connect_material_expressions(self.scalar(power_param, power, x - 250, y), "", f, "ExponentIn")
        return f


ADD, MUL, SUB = unreal.MaterialExpressionAdd, unreal.MaterialExpressionMultiply, unreal.MaterialExpressionSubtract

# --- rim overlay
rim = new_material("M_CorpseAuraRim")
rim.set_editor_property("used_with_skeletal_mesh", True)  # an overlay on the corpse: else the default material shows
g = G(rim)
f_rim = g.fresnel("RimPower", 2.2, -1200, 0)
f_edge = g.fresnel("EdgePower", 7.0, -1200, 250)
aura = g.vector("AuraColor", LOOKS["shadow"][0], -1000, -300)
edge = g.vector("EdgeColor", LOOKS["shadow"][1], -1000, -150)
edge_mix = g.one(unreal.MaterialExpressionSaturate, g.op(MUL, f_edge, g.scalar("EdgeMix", 1.6, -1000, 350), -800, 250), -650, 250)
lerp = g.node(unreal.MaterialExpressionLinearInterpolate, -500, -200)
MEL.connect_material_expressions(aura, "", lerp, "A")
MEL.connect_material_expressions(edge, "", lerp, "B")
MEL.connect_material_expressions(edge_mix, "", lerp, "Alpha")
# A slow wave climbing the body: the glow breathes upward, as the mist rises.
world = g.node(unreal.MaterialExpressionWorldPosition, -1400, 550)
height = g.node(unreal.MaterialExpressionComponentMask, -1200, 550)
for c, on in (("r", False), ("g", False), ("b", True), ("a", False)):
    height.set_editor_property(c, on)
MEL.connect_material_expressions(world, "", height, "")
phase = g.op(SUB, g.op(MUL, height, g.scalar("FlowFrequency", 0.06, -1200, 650), -1000, 580),
             g.op(MUL, g.node(unreal.MaterialExpressionTime, -1200, 750), g.scalar("FlowSpeed", 1.2, -1200, 850), -1000, 780), -800, 650)
wave = g.one(unreal.MaterialExpressionSine, phase, -650, 650)
breathe = g.op(ADD, g.scalar("FlowBase", 0.8, -650, 750), g.op(MUL, wave, g.scalar("FlowAmount", 0.2, -650, 850), -500, 800), -350, 700)
strength = g.op(MUL, g.op(ADD, f_rim, f_edge, -800, 100), breathe, -350, 100)
fade = g.scalar("Fade", 1.0, -350, 400)
emissive = g.op(MUL, g.op(MUL, lerp, g.scalar("Glow", 3.0, -350, -350), -200, -250), g.op(MUL, strength, fade, -200, 250), 0, -100)
# A raised soldier (W2-GP-36): the cold summon palette washes over the whole body under the rank outline. TintOpacity
# is 0 on a corpse; ADTEnemyCharacter sets DA_RankStyle's SummonTint and SummonTintOpacity on a soldier.
tint_amount = g.op(MUL, g.scalar("TintOpacity", 0.0, -200, 650), fade, 0, 650)
emissive = g.op(ADD, emissive, g.op(MUL, g.vector("TintColor", (0.11, 0.13, 0.16), -200, 750), tint_amount, 100, 700), 200, -50)
opacity = g.one(unreal.MaterialExpressionSaturate,
                g.op(ADD, g.op(MUL, g.op(MUL, strength, g.scalar("RimOpacity", 0.9, -200, 450), -50, 350), fade, 100, 400),
                     tint_amount, 200, 500), 350, 450)
MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(rim)
EAL.save_loaded_asset(rim, False)

# --- mist particles
mist = new_material("M_CorpseAuraMist")
mist.set_editor_property("two_sided", True)
mist.set_editor_property("used_with_niagara_sprites", True)

g = G(mist)
subuv = g.node(unreal.MaterialExpressionParticleSubUV, -900, 0)
subuv.set_editor_property("texture", tex)
subuv.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
pcol = g.node(unreal.MaterialExpressionParticleColor, -900, 300)
emissive = g.op(MUL, pcol, subuv, -500, 0, "RGB", "R")


def smooth(lo, hi, value, x, y):
    n = g.node(unreal.MaterialExpressionSmoothStep, x, y)
    MEL.connect_material_expressions(lo, "", n, "Min")
    MEL.connect_material_expressions(hi, "", n, "Max")
    MEL.connect_material_expressions(value, "", n, "Value")
    return n


# Over its life a tongue fades in, then out, so none pops in (designer, W2-GP-35). ParticleRelativeTime = the particle's
# normalized age (the Niagara sprite renderer binds Particles.NormalizedAge to it).
age = g.node(unreal.MaterialExpressionParticleRelativeTime, -1300, 700)
zero = g.scalar("LifeStart", 0.0, -1300, 800)
fade_in = smooth(zero, g.scalar("FadeInPortion", 0.3, -1300, 900), age, -1050, 750)
one = g.scalar("LifeEnd", 1.0, -1300, 1000)
fade_out = g.one(unreal.MaterialExpressionOneMinus,
                 smooth(g.op(SUB, one, g.scalar("FadeOutPortion", 0.45, -1300, 1100), -1150, 1050), one, age, -1050, 1000), -900, 1000)
life = g.op(MUL, fade_in, fade_out, -800, 850)
opacity = g.one(unreal.MaterialExpressionSaturate,
                g.op(MUL, g.op(MUL, g.op(MUL, subuv, g.scalar("OpacityGain", 1.4, -900, 500), -650, 450, "R", ""), pcol, -450, 450, "", "A"),
                     life, -350, 550), -250, 450)
MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(mist)
EAL.save_loaded_asset(mist, False)

# --- data asset
da_path = DATA + "/DA_RankStyle"
ds = unreal.load_asset(da_path) if EAL.does_asset_exist(da_path) else TOOLS.create_asset("DA_RankStyle", DATA, unreal.DTRankStyle, unreal.DataAssetFactory())
for rank, (color, edge_color, glow) in LOOKS.items():
    look = unreal.DTRankAuraLook()
    look.set_editor_property("aura_color", unreal.LinearColor(*color, 1.0))
    look.set_editor_property("edge_color", unreal.LinearColor(*edge_color, 1.0))
    look.set_editor_property("glow", glow)
    ds.set_editor_property(rank, look)
ds.set_editor_property("corpse_rim_material", rim)
# A standing soldier's light mist (mcp_make_soldier_mist.py makes NS_SoldierMist; designer, 2026-11-11).
soldier_mist = DIR + "/NS_SoldierMist"
if EAL.does_asset_exist(soldier_mist):
    ds.set_editor_property("summon_mist_system", unreal.load_asset(soldier_mist))
ds.set_editor_property("aura_delay", 0.2)        # PLACEHOLDER
ds.set_editor_property("aura_fade_in_time", 1.0)  # PLACEHOLDER
EAL.save_loaded_asset(ds, False)

bp = unreal.load_asset(BP)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("RankStyle", ds)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp, False)
L.log("CORPSE AURA rim %s mist %s style %s on %s" % (rim.get_name(), mist.get_name(), ds.get_name(), bp.get_name()))
L.log("DONE make_corpse_aura_assets")
