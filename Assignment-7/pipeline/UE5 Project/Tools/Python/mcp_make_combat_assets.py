# Combat block v1 assets (W2-GP-01): Souls, Unholy Impale, Raw Nova, Splinters, the Guard.
# Run through the Unreal MCP ProgrammaticToolset (execute_tool_script) with the editor open. Re-runnable:
# an asset that exists is reused, its properties are set again. Numbers: designer 2026-11-07 (W2-GP-01), canon.md.
import json

D = "/Game/DarkTouch/Data"
B = "/Game/DarkTouch/Blueprints"
A = "/Game/DarkTouch/Audio"
SOULS = {"tagName": "Resource.Souls"}


def ref(path):
    return {"refPath": path}


def exists(path):
    return execute_tool("editor_toolset.toolsets.asset.AssetTools.exists", json.dumps({"path": path}))["returnValue"]


def data_asset(name, cls):
    path = D + "/" + name
    if not exists(path):
        execute_tool("editor_toolset.toolsets.data_asset.DataAssetTools.create",
                     json.dumps({"folder_path": D, "asset_name": name, "asset_type": ref(cls)}))
    return path + "." + name


def blueprint(name, parent):
    path = B + "/" + name
    if not exists(path):
        execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.create",
                     json.dumps({"folder_path": B, "asset_name": name, "asset_type": ref(parent)}))
    compile_bp(path + "." + name)
    return path + "." + name


def compile_bp(path):
    execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.compile_blueprint", json.dumps({"blueprint": ref(path)}))


def setp(path, values):
    ok = execute_tool("editor_toolset.toolsets.object.ObjectTools.set_properties",
                      json.dumps({"instance": ref(path), "values": json.dumps(values)}))["returnValue"]
    if not ok:
        raise RuntimeError("set_properties failed on " + path)


def cdo(bp_path):
    pkg, name = bp_path.split(".")
    return pkg + ".Default__" + name + "_C"


def sound(name):
    return ref(A + "/" + name + "." + name)


def run():
    saved = []

    # --- The Guard ---
    guard_hp = data_asset("DA_Health_Guard", "/Script/Health.HealthConfig")
    setp(guard_hp, {"MaxHealth": 500})
    guard = data_asset("DA_Enemy_Guard", "/Script/DarkTouch.DTEnemyDefinition")
    setp(guard, {"DisplayName": "Guard", "Health": ref(guard_hp), "AttackDamage": 40.0, "AttackInterval": 2.0,
                 "AttackRange": 200.0, "AttackWindup": 0.6, "AttackRecovery": 0.4, "AttackRangeTolerance": 50.0,
                 "AggroRange": 2000.0, "MoveSpeed": 640.0, "TurnRate": 540.0, "TeamId": 1,
                 "OverheadBar": ref(D + "/DA_OverheadBar_Enemy.DA_OverheadBar_Enemy")})
    guard_bp = blueprint("BP_DTEnemy_Guard", "/Script/DarkTouch.DTEnemyCharacter")
    death = "/Game/Characters/Mannequins/Anims/Death/"
    setp(cdo(guard_bp), {
        "Definition": ref(guard),
        "BodyMesh": ref("/Game/DarkTouch/Characters/SKM_Guard.SKM_Guard"),
        "BodyAnimClass": ref("/Game/Variant_Combat/Anims/ABP_Manny_Combat.ABP_Manny_Combat_C"),
        "BodyMeshOffset": {"location": {"x": 0, "y": 0, "z": -89}, "rotation": {"pitch": 0, "yaw": -90, "roll": 0}, "scale": {"x": 1, "y": 1, "z": 1}},
        "AttackAnimation": ref("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"),
        "DeathAnimations": [ref(death + n + "." + n) for n in ["MM_Death_Front_01", "MM_Death_Back_01", "MM_Death_Left_01", "MM_Death_Right_01"]],
        "HitTakenSystem": ref("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage"),
        "AttackHitSounds": [sound("SW_Punch_Sound")],
    })
    compile_bp(guard_bp)

    # --- Unholy Impale: heavy single-target projectile ---
    impale_bp = blueprint("BP_DTProjectile_Impale", B + "/BP_DTProjectile.BP_DTProjectile_C")
    setp(cdo(impale_bp), {"VisualScale": {"x": 1.8, "y": 1.8, "z": 1.8}, "CollisionRadius": 15.0})
    compile_bp(impale_bp)
    impale_fx = data_asset("DA_SpellEffect_UnholyImpale", "/Script/DarkTouch.DTSpellEffect_Projectile")
    setp(impale_fx, {"ProjectileClass": ref(impale_bp.replace(".BP_DTProjectile_Impale", ".BP_DTProjectile_Impale_C")),
                     "Damage": 300.0, "ProjectileSpeed": 4000.0, "ProjectileLifetime": 10.0,
                     "CastSounds": [sound("SW_Deathbolt_Cast_1")], "ImpactSounds": [sound("SW_Unholy_Impale_Impact")]})
    impale = data_asset("DA_Spell_UnholyImpale", "/Script/Casting.SpellDefinition")
    setp(impale, {"DisplayName": "Unholy Impale", "CastTime": 2.0, "ResourceTag": SOULS, "ResourceCost": 3, "ResourceGain": 0,
                  "Effect": ref(impale_fx)})

    # --- Raw Nova: ground circle at the crosshair ---
    nova_fx = data_asset("DA_SpellEffect_RawNova", "/Script/DarkTouch.DTSpellEffect_GroundBurst")
    setp(nova_fx, {"Damage": 150.0, "Radius": 600.0, "MaxRange": 3000.0,
                   "CastSounds": [sound("SW_Deathbolt_Cast_1")], "ImpactSounds": [sound("SW_Rot_Impact_1")],
                   "HitSystem": ref("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage")})
    nova = data_asset("DA_Spell_RawNova", "/Script/Casting.SpellDefinition")
    setp(nova, {"DisplayName": "Raw Nova", "CastTime": 2.0, "ResourceTag": SOULS, "ResourceCost": 3, "ResourceGain": 0,
                "Effect": ref(nova_fx)})

    # --- Splinters: instant cone, 2 charges ---
    splinters_fx = data_asset("DA_SpellEffect_Splinters", "/Script/DarkTouch.DTSpellEffect_Cone")
    setp(splinters_fx, {"Damage": 30.0, "Length": 4000.0, "AngleDeg": 30.0, "BaseWidthInCasterWidths": 2.0, "MaxHeight": 400.0,
                        "CastSounds": [sound("SW_Swap_Impact_1")], "HitSounds": [sound("SW_Swap_Impact_2")], "MaxHitSounds": 3,
                        "HitSystem": ref("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage")})
    splinters = data_asset("DA_Spell_Splinters", "/Script/Casting.SpellDefinition")
    setp(splinters, {"DisplayName": "Splinters", "CastTime": 0.0, "MaxCharges": 2, "Cooldown": 5.0,
                     "ResourceTag": SOULS, "ResourceCost": 0, "ResourceGain": 1, "Effect": ref(splinters_fx)})

    # --- Deathbolt builds Souls ---
    bolt = D + "/DA_Spell_Deathbolt.DA_Spell_Deathbolt"
    setp(bolt, {"ResourceTag": SOULS, "ResourceGain": 1})

    # --- Souls and procs ---
    combat = data_asset("DA_CombatConfig", "/Script/DarkTouch.DTCombatConfig")
    setp(combat, {"SoulsMax": 6, "SoulsAtStart": 0, "SplintersSpell": ref(splinters), "SplintersProcChance": 0.1,
                  "MaxHeldSplintersProcs": 2, "EmpoweredDamageMultiplier": 2.0, "EmpoweredSoulsBonus": 1,
                  "FreeSpenderChancePerTarget": 0.05, "SplintersProcSounds": [sound("SW_Proc_Notification_1")],
                  "FreeSpenderSounds": [sound("SW_Proc_Notification_2")], "ProcVolume": 1.0, "PlayerRespawnDelay": 3.0})
    setp(D + "/DA_PlayerConfig.DA_PlayerConfig", {"Combat": ref(combat)})

    # --- Action bar: keys 1 Splinters, 2 Unholy Impale, 3 Deathbolt, 4 Raw Nova (index 4 = key 1) ---
    slots = ["None"] * 18
    slots[4] = ref(splinters)
    slots[5] = ref(impale)
    slots[6] = ref(bolt)
    slots[7] = ref(nova)
    setp(D + "/DA_ActionBar_Default.DA_ActionBar_Default", {"Slots": slots})

    paths = [p.split(".")[0] for p in [guard_hp, guard, guard_bp, impale_bp, impale_fx, impale, nova_fx, nova,
                                         splinters_fx, splinters, bolt, combat, D + "/DA_PlayerConfig.x",
                                         D + "/DA_ActionBar_Default.x"]]
    execute_tool("editor_toolset.toolsets.asset.AssetTools.save_assets", json.dumps({"asset_paths": paths}))
    return {"saved": paths}
