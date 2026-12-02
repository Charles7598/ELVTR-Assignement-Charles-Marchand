"""The spell variants (canon 2026-11-30, W2-GD-05 and W2-GD-06; Builds screen W2-UI-15). Editor tooling only, safe to
run twice. Builds /Game/DarkTouch/Data/DA_Variants (UVariantCatalog): the 26 variants, the 12 spells with their group,
unlock level and base text, the 6 variant slots; then sets on DA_MainMenu: Variants, PlayerConfig (the bar), the
equip sound.
UNLOCK LEVELS ARE PROVISIONAL (designer: 1 or 2 variants per level, the strongest last, everything by level 15; the
order is to be proposed). Change them here and run again.
usage: run_ue_python.ps1 -Engine <UE> -Script <full path>   (editor closed)"""
import unreal

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
DATA = "/Game/DarkTouch/Data"


def fail(msg):
    raise RuntimeError("PY_FAIL " + msg)


def load(path):
    asset = unreal.load_asset(path)
    if asset is None:
        fail("missing " + path)
    return asset


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        fail("could not save %s" % asset.get_name())


def tint(hex_srgb):
    """sRGB hex to linear colour."""
    def lin(c):
        c = c / 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    h = hex_srgb.lstrip("#")
    return unreal.LinearColor(lin(int(h[0:2], 16)), lin(int(h[2:4], 16)), lin(int(h[4:6], 16)), 1.0)


VIOLET, EMBER, BLOOD, GREEN, ICE, BLUE, GOLD, ASH, RED = (tint("#9b7bff"), tint("#e58a3a"), tint("#d9474a"), tint("#7ad36a"),
    tint("#7fc8ff"), tint("#6c9bef"), tint("#e0b44a"), tint("#8fb3a8"), tint("#e0533f"))

# Spell asset, group, unlock level (provisional for the 5 unlocked by level), base text.
SPELLS = [
    ("Deathbolt", "Fillers", 1, "Filler: a 1.75 s cast that hits the target and gives 1 Soul."),
    ("Splinters", "Fillers", 1, "A cone of stone splinters. 2 charges, 5 s recharge."),
    ("UnholyImpale", "Spenders", 1, "Single-target spender: the lance stays planted 10 s."),
    ("RawNova", "Spenders", 1, "Area spender: a circle on the ground."),
    ("Reap", "Army", 1, "Consume a corpse: your soldiers heal 1% of their health per second for 10 s."),
    ("Hunger", "Army", 1, "Devour one of your soldiers: you heal by its rank."),
    ("Raise", "Army", 1, "Raise a corpse as a soldier, for Spirit by its rank."),
    ("Swap", "Army", 5, "Swap places with a soldier up to 30 m away. 15 s cooldown."),
    ("Frenzy", "Army", 7, "Your soldiers deal 30% more damage and attack 30% faster for 10 s. 60 s cooldown."),
    ("Grasp", "Mastery", 4, "Hands rise from the ground and root enemies in the area for 4 s."),
    ("Rot", "Mastery", 8, "Curse a target: 12 damage per second for 10 s."),
    ("PowerOfBelow", "Mastery", 9, "15 s of faster casting: spenders instant, cast times halved. 120 s cooldown."),
]

# Spell, id, name, tint, unlock level (provisional), description (canon 2026-11-30).
VARIANTS = [
    ("Deathbolt", "Deathbolt.Piercing", "Piercing Bolt", VIOLET, 2, "Goes through the first enemy and hits the next one, with 40% less damage on the second."),
    ("Deathbolt", "Deathbolt.Marking", "Marking Bolt", RED, 5, "The enemy hit takes 15% more damage from your soldiers for 4 s."),
    ("Splinters", "Splinters.Heavy", "Heavy Splinters", EMBER, 2, "1 charge, a cone half as wide, damage doubled."),
    ("Splinters", "Splinters.Grave", "Grave Splinters", ASH, 6, "The splinters stay in the ground 3 s and slow enemies walking on them by 30%."),
    ("UnholyImpale", "UnholyImpale.Nailing", "Nailing Lance", ICE, 3, "The enemy hit is pinned in place 2 s; it still strikes around it."),
    ("UnholyImpale", "UnholyImpale.Executioner", "Executioner's Lance", BLOOD, 10, "40% more damage on a target under 30% health. If the lance kills it, 1 of the Souls spent comes back."),
    ("UnholyImpale", "UnholyImpale.Building", "Building Lance", GOLD, 14, "Each lance raises the damage of the next one by 25% for 3 s, stacking."),
    ("RawNova", "RawNova.Slow", "Slow Nova", VIOLET, 3, "Hits at 50% on impact, then again at 150% 2 s later."),
    ("RawNova", "RawNova.Guarding", "Guarding Nova", BLUE, 7, "Soldiers inside the circle get a shield of 10% of their health for 4 s."),
    ("Reap", "Reap.Regeneration", "Regeneration", GREEN, 4, "Your soldiers heal 2% of their health per second for 10 s."),
    ("Reap", "Reap.Damage", "Damage", RED, 8, "Your soldiers deal 15% more damage for 10 s."),
    ("Reap", "Reap.Defence", "Defence", BLUE, 12, "Your soldiers take 20% less damage for 10 s."),
    ("Hunger", "Hunger.Feast", "Feast", BLOOD, 4, "The heal cap rises by 10 points per rank, but the devoured soldier can never be raised again."),
    ("Hunger", "Hunger.Shared", "Shared Hunger", GREEN, 9, "Half the heal goes to you, half to your soldiers within 8 m."),
    ("Swap", "Swap.Smoke", "Smoke Swap", ASH, 6, "You and the swapped soldier move 20% faster for 5 s."),
    ("Swap", "Swap.Protective", "Protective Swap", BLUE, 10, "The swapped soldier gets a shield of 20% of its health for 5 s."),
    ("Frenzy", "Frenzy.Voracious", "Voracious Frenzy", BLOOD, 7, "Your soldiers heal 10% of the damage they deal during the rage."),
    ("Frenzy", "Frenzy.WarCry", "War Cry", EMBER, 11, "The cry also slows enemies within 10 m for 3 s."),
    ("Frenzy", "Frenzy.Focused", "Focused Frenzy", GOLD, 15, "One single soldier, but 75% instead of 30%."),
    ("Grasp", "Grasp.Greedy", "Greedy Hands", VIOLET, 5, "Rooted enemies take 15% more damage from every source."),
    ("Grasp", "Grasp.Thorned", "Thorned Hands", BLOOD, 11, "The root lasts 2 s instead of 4 s, but its damage is tripled."),
    ("Grasp", "Grasp.Creeping", "Creeping Hands", GREEN, 13, "The circle grows by 50% during the root and roots whoever walks in."),
    ("Rot", "Rot.Contagion", "Contagion", GREEN, 8, "When the cursed enemy dies, the curse jumps to the nearest enemy within 8 m, reset to 10 s."),
    ("Rot", "Rot.Weakening", "Weakening Rot", ASH, 12, "The cursed enemy deals 20% less damage while cursed."),
    ("PowerOfBelow", "PowerOfBelow.Long", "Long Power", BLUE, 9, "Lasts 20 s, cooldown 150 s."),
    ("PowerOfBelow", "PowerOfBelow.Rage", "Rage from Below", RED, 13, "Lasts 8 s, but spenders also deal 30% more damage."),
]
SLOT_LEVELS = [3, 5, 8, 10, 12, 15]   # provisional

spells = {name: load("%s/DA_Spell_%s" % (DATA, name)) for name, _, _, _ in SPELLS}

path = DATA + "/DA_Variants"
if EAL.does_asset_exist(path):
    catalog = load(path)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.VariantCatalog)
    catalog = TOOLS.create_asset("DA_Variants", DATA, unreal.VariantCatalog, factory)

spell_infos = []
for name, group, level, text in SPELLS:
    info = unreal.VariantSpellInfo()
    info.set_editor_property("spell", spells[name])
    info.set_editor_property("category", group)
    info.set_editor_property("unlock_level", level)
    info.set_editor_property("base_description", text)
    spell_infos.append(info)

variants = []
for spell, vid, name, colour, level, text in VARIANTS:
    v = unreal.VariantInfo()
    v.set_editor_property("id", vid)
    v.set_editor_property("spell", spells[spell])
    v.set_editor_property("display_name", name)
    v.set_editor_property("description", text)
    v.set_editor_property("tint", colour)
    v.set_editor_property("unlock_level", level)
    variants.append(v)

catalog.set_editor_property("spells", spell_infos)
catalog.set_editor_property("variants", variants)
catalog.set_editor_property("slot_unlock_levels", SLOT_LEVELS)
save(catalog)

config = load(DATA + "/DA_MainMenu")
config.set_editor_property("variants", catalog)
config.set_editor_property("player_config", load(DATA + "/DA_PlayerConfig"))
config.set_editor_property("equip_sound", load("/Game/DarkTouch/Audio/SW_Apply_Variant_in_UI"))
save(config)

unreal.log("PY_ VARIANTS: %d variants, %d spells, %d slots" % (len(variants), len(spell_infos), len(SLOT_LEVELS)))
unreal.log("PY_DONE make_variants")

# --- Each spell effect knows the ids of its variants (the numbers are the canon defaults of the C++; tune them on the
#     effect assets, category "Variants") ---
EFFECT_VARIANTS = {
    "DA_SpellEffect_Deathbolt": {"pierce_variant": "Deathbolt.Piercing", "mark_variant": "Deathbolt.Marking"},
    "DA_SpellEffect_UnholyImpale": {"pin_variant": "UnholyImpale.Nailing", "execute_variant": "UnholyImpale.Executioner",
                                    "build_up_variant": "UnholyImpale.Building"},
    "DA_SpellEffect_Splinters": {"heavy_variant": "Splinters.Heavy", "grave_variant": "Splinters.Grave"},
    "DA_SpellEffect_RawNova": {"second_hit_variant": "RawNova.Slow", "guard_variant": "RawNova.Guarding"},
    "DA_SpellEffect_Grasp": {"greedy_variant": "Grasp.Greedy", "thorned_variant": "Grasp.Thorned", "creeping_variant": "Grasp.Creeping"},
    "DA_SpellEffect_ReapSpirit": {"regen_variant": "Reap.Regeneration", "damage_variant": "Reap.Damage", "defence_variant": "Reap.Defence"},
    "DA_SpellEffect_ReapFlesh": {"regen_variant": "Reap.Regeneration", "damage_variant": "Reap.Damage", "defence_variant": "Reap.Defence"},
    "DA_SpellEffect_Hunger": {"feast_variant": "Hunger.Feast", "shared_variant": "Hunger.Shared"},
    "DA_SpellEffect_Swap": {"smoke_variant": "Swap.Smoke", "protective_variant": "Swap.Protective"},
    "DA_SpellEffect_Frenzy": {"voracious_variant": "Frenzy.Voracious", "war_cry_variant": "Frenzy.WarCry", "focused_variant": "Frenzy.Focused"},
    "DA_SpellEffect_Rot": {"contagion_variant": "Rot.Contagion", "weakening_variant": "Rot.Weakening"},
    "DA_SpellEffect_PowerOfBelow": {"long_variant": "PowerOfBelow.Long", "rage_variant": "PowerOfBelow.Rage"},
}
known = {v[1] for v in VARIANTS}
for asset_name, props in EFFECT_VARIANTS.items():
    effect = load("%s/%s" % (DATA, asset_name))
    for prop, vid in props.items():
        if vid not in known:
            fail("%s: %s is not a variant of the catalog" % (asset_name, vid))
        effect.set_editor_property(prop, vid)
    save(effect)
unreal.log("PY_ VARIANT EFFECTS: %d effect assets know their variants" % len(EFFECT_VARIANTS))
unreal.log("PY_DONE make_variants (effects)")

# --- The variants' looks (DA_VariantLooks): the order markers' ring decal, one pattern and colour per look ---
RINGS_DIR = "/Game/DarkTouch/VFX/OrderMarkers"
ring = lambda name: load("%s/T_OrderRing_%s" % (RINGS_DIR, name))
LOOKS = {   # look: (pattern, colour, radius x capsule radius, spin deg/s)
    unreal.DTVariantLook.SHIELD: ("Protect", tint("#6c9bef"), 3.4, 20.0),
    unreal.DTVariantLook.SLOW: ("Move", tint("#7fc8ff"), 3.0, 12.0),
    unreal.DTVariantLook.VULNERABLE: ("Attack", tint("#e0533f"), 3.0, 40.0),
    unreal.DTVariantLook.WEAKENED: ("Corpse", tint("#9b7bff"), 3.0, -20.0),
    unreal.DTVariantLook.HASTE: ("Aim", tint("#8fe0a8"), 2.8, 90.0),
    unreal.DTVariantLook.LIFESTEAL: ("Corpse", tint("#7ad36a"), 4.0, 30.0),   # outside Frenzy's own circle (Voracious)
    unreal.DTVariantLook.EMPOWERED: ("Attack", tint("#e58a3a"), 3.2, -35.0),
    unreal.DTVariantLook.GUARDED: ("Protect", tint("#e0b44a"), 3.4, -20.0),
}
looks_path = DATA + "/DA_VariantLooks"
if EAL.does_asset_exist(looks_path):
    looks = load(looks_path)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.DTVariantLookStyle)
    looks = TOOLS.create_asset("DA_VariantLooks", DATA, unreal.DTVariantLookStyle, factory)
looks.set_editor_property("decal_material", load(RINGS_DIR + "/M_OrderDecal"))
rings = {}
for look, (pattern, colour, radius, spin) in LOOKS.items():
    entry = unreal.DTVariantRingLook()
    entry.set_editor_property("pattern", ring(pattern))
    entry.set_editor_property("color", colour)
    entry.set_editor_property("radius_scale", radius)
    entry.set_editor_property("spin_speed", spin)
    rings[look] = entry
looks.set_editor_property("rings", rings)
looks.set_editor_property("accent_pattern", ring("Aim"))
looks.set_editor_property("zone_pattern", ring("Corpse"))
looks.set_editor_property("pending_pattern", ring("Move"))
save(looks)

player_config = load(DATA + "/DA_PlayerConfig")
player_config.set_editor_property("variants", catalog)
player_config.set_editor_property("variant_looks", looks)
save(player_config)
unreal.log("PY_ VARIANT LOOKS: %d rings, set on DA_PlayerConfig" % len(rings))
unreal.log("PY_DONE make_variants (looks)")
