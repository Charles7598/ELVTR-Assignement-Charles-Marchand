#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "DTCheatManager.generated.h"

class ADTPlayerCharacter;
class USkeletalMeshComponent;

/**
 * Debug console commands (PIE / development builds). Type them in the ~ console.
 */
UCLASS()
class DARKTOUCH_API UDTCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/** Same as the right click: shows or hides the mouse cursor, and logs the resulting state. */
	UFUNCTION(Exec)
	void DTToggleCursor();

	/** Opens the pause menu on a page (0 main, 1 settings, 2 debug) and logs its state. */
	UFUNCTION(Exec)
	void DTPauseMenu(int32 Page = 0);

	/** Sends the pause key through the input system, as if it was pressed on the game window, and logs the result. */
	UFUNCTION(Exec)
	void DTPressPauseKey();

	/** Hits the player Count times (DebugHitDamage each): tests pushback. */
	UFUNCTION(Exec)
	void DTHitPlayer(int32 Count = 1);

	/** Hits the player once from a side: Angle in degrees relative to its facing (0 front, 90 right, 180 back, -90 left). Tests the directional hit reacts. */
	UFUNCTION(Exec)
	void DTHitPlayerFrom(float Angle = 0.f);

	/** Stuns the player. Duration <= 0 uses DebugStunDuration from the player config. */
	UFUNCTION(Exec)
	void DTStunPlayer(float Duration = -1.f);

	/** Switches the aim resolver (raw / soft target). Same as the debug key. */
	UFUNCTION(Exec)
	void DTAimMode();

	/** Back to full health. */
	UFUNCTION(Exec)
	void DTRevivePlayer();

	/** Casts the spell in action bar slot Slot (1-based, as on the bar: Deathbolt is 7), same as pressing its key. */
	UFUNCTION(Exec)
	void DTCastSlot(int32 Slot = 7);

	/** Launches the spell being placed on the ground, same as the left click. */
	UFUNCTION(Exec)
	void DTConfirmPlacement();

	/** Sets the player's Souls (clamped to the cap). */
	UFUNCTION(Exec)
	void DTSouls(int32 Count = 6);

	/** Forces a Splinters proc (a charge and an empowered hit), as if a spell had procced. */
	UFUNCTION(Exec)
	void DTProcSplinters();

	/** Brings every enemy of the level back to its spawn point, alive at full health. The player's soldiers stay
	 *  soldiers, unless bAlsoSoldiers (DTResetEnemies 1): then they leave the army and are enemies again. */
	UFUNCTION(Exec)
	void DTResetEnemies(bool bAlsoSoldiers = false);

	/** Logs the fight: player HP, Souls, Splinters charges and procs; each enemy's state, HP and distance. */
	UFUNCTION(Exec)
	void DTCombatReport();

	/** Rebinds a player-mappable key, e.g. "DTRebind Slot07 T". Saved in the player's input settings. */
	/** Holds the move keys for Seconds, as if pressed: X = right (+) / left (-), Y = forward (+) / backward (-). E.g.
	 *  "DTSimMove 0 -1 1.5" runs backward 1.5 s then stops. Logs the facing and the locomotion clip (LogDTPlayer). */
	UFUNCTION(Exec)
	void DTSimMove(float X = 0.f, float Y = 1.f, float Seconds = 1.f);

	/** Presses jump once (same as the key) and logs the locomotion for 2 s. */
	UFUNCTION(Exec)
	void DTSimJump();

	/** Turns the view (crosshair) by Degrees of yaw at once, like a fast mouse flick. */
	UFUNCTION(Exec)
	void DTSimLook(float Degrees = 90.f);

	UFUNCTION(Exec)
	void DTRebind(FName MappingName, FName KeyName);

	/** Logs, for every enemy: the anim instance of its hidden animation mesh and of its visible mesh, the locomotion
	 *  clip, and how far each mesh's right hand is from its reference pose (0 = stuck in the A-pose) (LogDTCheat). */
	UFUNCTION(Exec)
	void DTDebugGuards();

	/** Kills every living enemy within Radius cm of the player (0 = all), as if the player hit it: to watch the deaths.
	 *  DTResetEnemies brings them back. */
	UFUNCTION(Exec)
	void DTKillEnemies(float Radius = 0.f);

	/** Adds Spirit (negative removes), never above the cap: to try Raise on every rank. */
	UFUNCTION(Exec)
	void DTGiveSpirit(int32 Amount = 100);

	/** Summons a soldier already raised at the player's side, free (Rank 0 Shadow, 1 Asset, 2 Ace, 3 General). */
	UFUNCTION(Exec)
	void DTSummonSoldier(int32 Rank = 0);

	/** Every spell off cooldown, charges full. */
	UFUNCTION(Exec)
	void DTResetCooldowns();

	/** Tilts the view (and the crosshair) by Degrees of pitch at once (negative: down). */
	UFUNCTION(Exec)
	void DTSimPitch(float Degrees = -20.f);

	/** Puts every soldier of the army in command group Group (1-based, like Ctrl+1/2/3). */
	UFUNCTION(Exec)
	void DTGroupAll(int32 Group = 1);

	/** Selects command group Group (1-based), as Ctrl+Group does: the order bar opens. */
	UFUNCTION(Exec)
	void DTSelectGroup(int32 Group = 1);

	/** Gives the selected group an order: 1 Attack, 2 Protect, 3 Move (the order bar's keys). */
	UFUNCTION(Exec)
	void DTOrder(int32 Order = 3);

	/** Equips (or removes) a spell variant for this run, e.g. "DTVariant Deathbolt.Piercing"; no id = logs the equipped
	 *  ones. Not saved: the Builds screen is where variants are kept. */
	UFUNCTION(Exec)
	void DTVariant(FName VariantId = NAME_None);

	/** Right click while a spell waits for a mouse choice (Reap: eat the corpse for health). */
	UFUNCTION(Exec)
	void DTAlternateChoice();

	/** Logs the army: each soldier, alive or fallen, its health, its AI state and its distance to the player. */
	UFUNCTION(Exec)
	void DTArmyReport();

	/** Kills the player's soldiers (to try reviving them with Raise). */
	UFUNCTION(Exec)
	void DTKillSoldiers();

	/** Measures the Hero cloak cloth for Seconds of play: logs whether it simulates (LOD, instances, suspended) and how
	 *  far the simulated particles move away from where the skinned (animated) mesh puts them, pinned and free particles
	 *  apart (LogDTCheat). Play normally while it runs. */
	UFUNCTION(Exec)
	void DTClothProbe(float Seconds = 4.f);

private:
	ADTPlayerCharacter* GetPlayerCharacter() const;
	void TickClothProbe();

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> ClothProbeMesh;
	TArray<double> ClothProbeMaxGap;
	TArray<double> ClothProbeGapSum;
	TArray<float> ClothProbeAllowed;
	int32 ClothProbeFrames = 0;
	int32 ClothProbeEmptyFrames = 0;
	double ClothProbeEndTime = 0.0;
	FTimerHandle ClothProbeTimer;
};
