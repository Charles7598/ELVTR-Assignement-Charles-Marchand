"""Reap and Raise, first version (designer, 2026-11-11, W2-GP-36/37/38, W2-AI-01). Editor tooling only, safe to run twice.
- The right click answers the Reap choice while it waits (no key of its own: it also shows the cursor, 2026-11-08)
- Raise: DA_SpellEffect_Raise + DA_Spell_Raise (2 s cast, 8 m, Spirit by rank, revive 60 %, levitates 2 s)
- Reap: the key DA_Spell_Reap (DA_SpellEffect_ReapChoice) asks for a click:
    left  = DA_Spell_ReapSpirit (instant, +5 Spirit), right = DA_Spell_ReapFlesh (2 s cast, +20 % health)
  both: 0.5 s GCD, 8 m, eat the corpse, army buff 1 %/s for 10 s
- Raise and Reap on free action bar slots (keys Q and E when free)
- DA_DarkTouchUIStyle: the Spirit bar fill
Sounds: the imported candidates (sons.csv SND-012, 013, 015), one each for the first version.
usage: run_ue_python.ps1 -Script make_reap_raise_assets.py   (editor closed, after the C++ build)"""
import unreal

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
DATA = "/Game/DarkTouch/Data"
AUDIO = "/Game/DarkTouch/Audio"
SPIRIT = "Resource.Spirit"
RANGE = 800.0          # W2-GP-37: 8 m for Raise and Reap
RAISE_CAST = 2.0       # W2-GP-37 (note: "2sec de cast")
REAP_GCD = 0.5         # canon W1-GP-21
REAP_CAST = 2.0        # canon: right click 2 s
PREFERRED_SLOTS = (0, 1, 2, 3, 9, 10, 11)  # Q, E, R, F, Shift+Q, Shift+E, Shift+R (bar buttons 6-12)


def fail(msg):
    raise RuntimeError("PY_FAIL " + msg)


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        fail("could not save " + asset.get_name())


def load(path):
    asset = unreal.load_asset(path)
    if asset is None:
        fail("missing " + path)
    return asset


def data_asset(name, cls):
    path = DATA + "/" + name
    if EAL.does_asset_exist(path):
        asset = unreal.load_asset(path)
        if not isinstance(asset, cls):
            fail("%s exists but is a %s" % (path, type(asset).__name__))
        return asset
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return TOOLS.create_asset(name, DATA, cls, factory)


def tag(name):
    t = unreal.GameplayTag()
    t.import_text('(TagName="%s")' % name)
    if str(t.export_text()).find(name) < 0:
        fail("gameplay tag not found: " + name)
    return t


def text(s):
    return unreal.Text(s)


# --- Right click: no key of its own. The right click shows the cursor (designer, 2026-11-08) and, while the Reap
# key waits for its choice, answers it (ADTPlayerCharacter::HandleToggleCursor).

# --- Sounds (one candidate each, first version) ---
raise_cast = load(AUDIO + "/SW_Revive_Cast_1")
raise_rise = load(AUDIO + "/Potential_Revive_Impact/SW_Dark_fantasy_necroma_1_1793892484877")
reap_eat = load(AUDIO + "/SW_Reap_Impact_1")

NO_CORPSE = "Aucun cadavre sous le viseur à 8 m."

# --- Raise ---
raise_fx = data_asset("DA_SpellEffect_Raise", unreal.DTSpellEffect_Raise)
cost = unreal.DTRankValues()
cost.set_editor_property("shadow", 50)
cost.set_editor_property("asset", 75)
cost.set_editor_property("ace", 110)
cost.set_editor_property("general", 150)
raise_fx.set_editor_property("cost", cost)
raise_fx.set_editor_property("revive_percent", 60)
raise_fx.set_editor_property("levitate_time", 2.0)
raise_fx.set_editor_property("rise_height", 80.0)
raise_fx.set_editor_property("range", RANGE)
raise_fx.set_editor_property("cast_sounds", [raise_cast])
raise_fx.set_editor_property("rise_sounds", [raise_rise])
raise_fx.set_editor_property("no_corpse_text", text(NO_CORPSE))
raise_fx.set_editor_property("army_full_text", text("Ton armée est complète ({Max} places)."))
raise_fx.set_editor_property("not_enough_spirit_text", text("Pas assez de Spirit : ce {Rank} en coûte {Cost}, tu en as {Spirit}."))
raise_fx.set_editor_property("spirit_max_too_low_text", text("Un {Rank} coûte {Cost} Spirit : ta réserve n'en contient que {Max}. Pas encore à ta portée."))
save(raise_fx)

raise_spell = data_asset("DA_Spell_Raise", unreal.SpellDefinition)
raise_spell.set_editor_property("display_name", text("Raise"))
raise_spell.set_editor_property("cast_time", RAISE_CAST)
raise_spell.set_editor_property("cooldown", 0.0)
raise_spell.set_editor_property("resource_tag", tag(SPIRIT))
raise_spell.set_editor_property("resource_cost", 0)  # Priced by the corpse's rank (DA_SpellEffect_Raise).
raise_spell.set_editor_property("variable_cost", True)
raise_spell.set_editor_property("resource_gain", 0)
raise_spell.set_editor_property("castable_while_moving", False)
raise_spell.set_editor_property("effect", raise_fx)
save(raise_spell)


# --- Reap ---
def reap_effect(name, heal):
    fx = data_asset(name, unreal.DTSpellEffect_Reap)
    fx.set_editor_property("heal_percent", heal)
    fx.set_editor_property("buff_duration", 10.0)
    fx.set_editor_property("buff_heal_per_second", 0.01)
    fx.set_editor_property("range", RANGE)
    fx.set_editor_property("consume_sounds", [reap_eat])
    fx.set_editor_property("no_corpse_text", text(NO_CORPSE))
    save(fx)
    return fx


def reap_spell(name, label, fx, cast_time, gain):
    spell = data_asset(name, unreal.SpellDefinition)
    spell.set_editor_property("display_name", text(label))
    spell.set_editor_property("cast_time", cast_time)
    spell.set_editor_property("cooldown", 0.0)
    spell.set_editor_property("resource_tag", tag(SPIRIT))
    spell.set_editor_property("resource_cost", 0)
    spell.set_editor_property("resource_gain", gain)
    spell.set_editor_property("variable_cost", True)  # Its corpse must still be there when it fires (else: not paid, no fire).
    spell.set_editor_property("triggers_global_cooldown", True)
    spell.set_editor_property("override_global_cooldown", True)
    spell.set_editor_property("global_cooldown_override", REAP_GCD)
    spell.set_editor_property("castable_while_moving", False)
    spell.set_editor_property("effect", fx)
    save(spell)
    return spell


left = reap_spell("DA_Spell_ReapSpirit", "Reap : Spirit", reap_effect("DA_SpellEffect_ReapSpirit", 0.0), 0.0, 5)
right = reap_spell("DA_Spell_ReapFlesh", "Reap : dévorer", reap_effect("DA_SpellEffect_ReapFlesh", 0.2), REAP_CAST, 0)

choice = data_asset("DA_SpellEffect_ReapChoice", unreal.DTSpellEffect_ReapChoice)
choice.set_editor_property("left_click_spell", left)
choice.set_editor_property("right_click_spell", right)
choice.set_editor_property("range", RANGE)
choice.set_editor_property("no_corpse_text", text(NO_CORPSE))
choice.set_editor_property("prompt_text", text("Clic gauche : +5 Spirit     Clic droit : dévorer (+20 % PV, 2 s)"))
save(choice)
reap = reap_spell("DA_Spell_Reap", "Reap", choice, 0.0, 0)

# --- Action bar ---
bar = load(DATA + "/DA_ActionBar_Default")
slots = list(bar.get_editor_property("slots"))
while len(slots) < 12:
    slots.append(None)
for spell in (raise_spell, reap):
    if spell in slots:
        continue
    free = [i for i in PREFERRED_SLOTS if slots[i] is None]
    if not free:
        fail("no free action bar slot for " + spell.get_name())
    slots[free[0]] = spell
bar.set_editor_property("slots", slots)
save(bar)
layout = ["%d:%s" % (i, s.get_name() if s else "-") for i, s in enumerate(slots)]

# --- Spirit bar colour ---
style = load("/Game/DarkTouch/UI/DA_DarkTouchUIStyle")
fills = style.get_editor_property("bar_fills")
if "Spirit" not in [str(k) for k in fills.keys()]:
    default_fills = unreal.get_default_object(type(style)).get_editor_property("bar_fills")
    spirit_fill = [v for k, v in default_fills.items() if str(k) == "Spirit"]
    if not spirit_fill:
        fail("the C++ style has no Spirit fill (build first)")
    fills["Spirit"] = spirit_fill[0]
    style.set_editor_property("bar_fills", fills)
    save(style)

unreal.log("PY_ REAP RAISE bar " + " ".join(layout))
unreal.log("PY_DONE make_reap_raise_assets")
