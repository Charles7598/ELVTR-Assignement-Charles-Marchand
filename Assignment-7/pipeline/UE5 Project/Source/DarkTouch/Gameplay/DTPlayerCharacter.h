#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "GenericTeamAgentInterface.h"
#include "DTInputConfig.h"
#include "ArmyComponent.h"
#include "DTPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UCastingComponent;
class UAudioComponent;
class UAimingComponent;
class UActionBarComponent;
class UDecalComponent;
class UDTSpellEffect;
class UCameraRigComponent;
class UHealthComponent;
class UResourcePoolComponent;
class UDTPlayerCombatComponent;
class UDTPlayerConfig;
class UInputAction;
class UInputMappingContext;
class USkeletalMesh;
class USkeletalMeshComponent;
class UIKRetargeter;
class UNiagaraComponent;
class UNiagaraSystem;
class UAnimInstance;
class USpellDefinition;
class ULayeredCharacterAnimInstance;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTStunStartedSignature, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDTStunEndedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDTControlsRebuiltSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDTPlayerMessageSignature, FText, Message, bool, bError);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTChoiceChangedSignature, USpellDefinition*, ChoiceSpell);

class UArmyComponent;
class UDTReapBuffComponent;
class UDTOrderMarkerComponent;
class ADTEnemyCharacter;
enum class EDTRank : uint8;

/** One order of the order bar (W2-UI-11, "La Bascule"): which action bar slot gives it and how the slot shows it. */
USTRUCT(BlueprintType)
struct FDTOrderSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	EArmyOrder Order = EArmyOrder::None;

	/** Action bar slot (0-based, as the input SlotActions: 0 = A/Q, 1 = E, 2 = R by default). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "0"))
	int32 SlotIndex = 0;

	/** Icon and name shown in the slot while a group is selected (a spell asset used for display only, never cast). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	TObjectPtr<USpellDefinition> Display;
};

/**
 * The player: a mage who casts from the hand toward the screen-centre crosshair.
 * Glue only: every rule lives in the GameSystems components (Casting, Aiming, CameraRig, Health),
 * every number in UDTPlayerConfig. The Blueprint subclass only assigns the mesh and animations.
 */
UCLASS()
class DARKTOUCH_API ADTPlayerCharacter : public ACharacter, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	ADTPlayerCharacter(const FObjectInitializer& ObjectInitializer);

	/** All the player's numbers and system configs. Required. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch")
	TObjectPtr<UDTPlayerConfig> PlayerConfig;

	/** The player's single mesh: body and cursed arm together (the arm has its own material slot). Left empty = keep the mesh set on the Mesh component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TSubclassOf<UAnimInstance> BodyAnimClass;

	/** Mesh placement inside the capsule (feet on the ground, facing forward). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FTransform BodyMeshOffset;

	/**
	 * Optional mesh on its own skeleton that the player sees. When set (with VisualRetargeter), BodyMesh only runs the
	 * animation, hidden, on the animation skeleton, and this mesh copies its pose through VisualRetargeter.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> VisualBodyMesh;

	/** IK Retargeter from BodyMesh's skeleton to VisualBodyMesh's skeleton. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UIKRetargeter> VisualRetargeter;

	/** The component that shows VisualBodyMesh. */
	USkeletalMeshComponent* GetVisualMesh() const { return VisualMesh; }

	/** Mystic aura rising from the arm (Niagara, it samples the bones of the mesh it is attached to). Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UNiagaraSystem> ArmAuraSystem;

	/** Bone of the visible mesh the aura is attached to: its local-space emitters (the smoke clinging to the arm) follow
	 *  that bone as the arm swings. None = the mesh root. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FName ArmAuraAttachBone;

	/** Plays ArmAuraSystem on the visible body mesh. */
	UNiagaraComponent* GetArmAura() const { return ArmAura; }

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTStunStartedSignature OnStunStarted;

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTStunEndedSignature OnStunEnded;

	/** The controls were (re)built, e.g. after the player switched keyboard layout. Refresh key labels on this. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTControlsRebuiltSignature OnControlsRebuilt;

	/**
	 * Builds the input mapping context of an input config for a keyboard layout: every default key is translated to
	 * the FKey the engine really sends on that layout. Static so tests can check the keys without a player.
	 */
	static UInputMappingContext* BuildMappingContextForLayout(UObject* Outer, const UDTInputConfig* Input, EDTKeyboardLayoutMode Mode, TSet<TObjectPtr<UInputAction>>& OutShiftChordedActions);

	/** Rebuilds the default keys for the keyboard layout in use now. Keys the player rebound are kept. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Input")
	void RefreshControlsForKeyboardLayout();

	/** What the keycap of a key shows (digit for a number-row key, e.g. AZERTY Quote -> "3"). For button labels. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Input")
	FText GetKeycapLabel(FKey Key) const;

	/** Stuns the player: interrupts the cast (no other penalty), blocks casting and movement for Duration. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ApplyStun(float Duration);

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsStunned() const { return bStunned; }

	/** Casts the spell in action bar slot SlotIndex (0-based). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void CastSlot(int32 SlotIndex);

	/** Launches the spell being placed on the ground. It stays in placement if it cannot go yet. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ConfirmPlacement();

	/** The spell whose zone is being placed on the ground, waiting for the left click. Null = none. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	USpellDefinition* GetPlacingSpell() const { return PlacingSpell; }

	/** Right click: the second choice of the spell waiting for a mouse choice (Reap: eat the corpse for health). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ConfirmAlternateChoice();

	/** The spell waiting for a mouse choice (the Reap key: left or right click). Null = none. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	USpellDefinition* GetChoiceSpell() const { return ChoiceSpell; }

	/** The corpse under the crosshair that a corpse spell would take now (highlighted). Null = none. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	ADTEnemyCharacter* GetAimedCorpse() const;

	/** A short message for the player (a refused Raise, the Reap prompt...). bError: a refusal. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTPlayerMessageSignature OnPlayerMessage;

	/** Selects command group Group (0-based; Ctrl+1/2/3); the selected one again unselects it. Returns the selection.
	 *  While a group is selected the action bar is the order bar (OrderSlots): its order keys give the order, the
	 *  other keys do nothing (W2-UI-11, "La Bascule"). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	int32 SelectCommandGroup(int32 Group);

	/** Gives Order to the selected group and goes back to the spells. Attack: the enemy under the crosshair (refused
	 *  with none); Move: the ground under the crosshair, at most OrderMoveRange away; Protect: the player. Returns
	 *  true when the order was given. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	bool GiveOrder(EArmyOrder Order);

	/** The order slot SlotIndex holds on the order bar. False when that slot holds no order. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Army")
	bool GetOrderInSlot(int32 SlotIndex, FDTOrderSlot& OutSlot) const;

	/** The order bar: each order, its slot and how it shows. Default (provisional): Attack on A, Protect on E,
	 *  Move on R (slots 0, 1, 2). The Blueprint assigns the Display assets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	TArray<FDTOrderSlot> OrderSlots;

	/** Attack: how far the enemy under the crosshair can be, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army", meta = (ClampMin = "0", Units = "cm"))
	float OrderAimRange = 4000.f;

	/** Attack: how far from the crosshair ray the enemy may stand (angle in degrees, and a radius in cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army", meta = (ClampMin = "0", Units = "deg"))
	float OrderAimAngle = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army", meta = (ClampMin = "0", Units = "cm"))
	float OrderAimRadius = 150.f;

	/** Move: the farthest the ordered place can be from the player, in cm (the aimed point is brought back). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army", meta = (ClampMin = "0", Units = "cm"))
	float OrderMoveRange = 4000.f;

	/** Move: the aimed point steps back toward the player this far before looking for the ground (a wall's foot, not its top). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army", meta = (ClampMin = "0", Units = "cm"))
	float OrderWallStepBack = 60.f;

	/** Message when a group is selected (empty: none; the order bar shows the group). Format: {Group} (1-based), {Count}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText GroupSelectedFormat;

	/** Message when the group key is pressed again (no order given). Format: {Group}, {Count}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText GroupUnselectedFormat = NSLOCTEXT("DTPlayer", "GroupUnselectedNoOrder", "Groupe {Group} : pas d'ordre");

	/** Messages when an order is given. Format: {Group}, {Count} (soldiers who got it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText AttackOrderFormat = NSLOCTEXT("DTPlayer", "AttackOrder", "Groupe {Group} : à l'attaque");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText ProtectOrderFormat = NSLOCTEXT("DTPlayer", "ProtectOrder", "Groupe {Group} : protège le maître");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText MoveOrderFormat = NSLOCTEXT("DTPlayer", "MoveOrder", "Groupe {Group} : en position");

	/** Refusals: Attack with no enemy under the crosshair; an order to a group with no soldier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText NoEnemyAimedText = NSLOCTEXT("DTPlayer", "OrderNoEnemy", "Vise un ennemi");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch|Army")
	FText EmptyGroupFormat = NSLOCTEXT("DTPlayer", "OrderEmptyGroup", "Groupe {Group} : aucun soldat");

	/** A spell started or stopped waiting for a mouse choice (null = none now). */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTChoiceChangedSignature OnChoiceChanged;

	/** Casts a corpse spell (Raise, Reap) on the corpse under the crosshair: refuses with a message if it cannot. */
	bool CastOnAimedCorpse(USpellDefinition* Spell);

	/** Casts a spell on one of the player's soldiers (Swap, Hunger), the one under the crosshair: refuses with a message if there is none. */
	bool CastOnAimedSoldier(USpellDefinition* Spell);

	/** Debug: adds Spirit (negative removes), within the cap. */
	void DebugGiveSpirit(int32 Amount);

	/** The controller turns the character toward the camera every frame, except while it is turned around to run
	 *  backward (the movement component then drives the facing). */
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime = 0.f) override;

	/** The key currently bound to an input action, and whether it needs Shift. For button labels. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Input")
	bool GetActionKeyBinding(const UInputAction* Action, FKey& OutKey, bool& bOutWithShift) const;

	/** Debug: takes N hits of DebugHitDamage each. */
	void DebugHit(int32 Count);

	/** Debug: one hit of DebugHitDamage coming from Angle degrees around the facing (0 front, 90 right). */
	void DebugHitFrom(float Angle);

	/** Debug: back to full health and alive. */
	void DebugRevive();

	/** Debug (pause menu Debug page): Souls to their cap. */
	void DebugFillSouls();

	/** Debug: a soldier of DebugSoldierClass and this rank, raised at once at the player's side, free. Null if the
	 *  army is full or the class is missing. */
	ADTEnemyCharacter* DebugSummonSoldier(EDTRank Rank);

	/** Debug: kills every enemy (not the soldiers) within Radius cm (0 = everywhere). Returns how many. */
	int32 DebugKillEnemies(float Radius);

	/** Debug: every enemy back to its start, alive (bAlsoSoldiers: the soldiers too, as enemies). Returns how many. */
	int32 DebugResetEnemies(bool bAlsoSoldiers);

	/** Debug: every spell off cooldown, charges full, no global cooldown. */
	void DebugResetCooldowns();

	/** Debug bridge for tools that cannot type in the console (the editor MCP): a command written here on the native
	 *  class defaults (Default__DTPlayerCharacter) is run once, in PIE, as a console command of the local player,
	 *  then cleared. Development builds only. */
	UPROPERTY(EditAnywhere, Transient, Category = "Dark Touch|Debug")
	FString DebugPendingConsoleCommand;

	/** Debug: holds a movement input (X = right, Y = forward, like the move keys) for Seconds, as if the keys were
	 *  held, and logs the facing (actor, visible body, aim) and the locomotion clip every 0.1 s meanwhile and 1 s
	 *  after. */
	void DebugSimMove(FVector2D Axis, float Seconds);

	/** Debug: presses jump (same as the jump key) and logs the locomotion for 2 s. */
	void DebugSimJump();

	/** Debug: turns the view (the crosshair) by Degrees of yaw at once. */
	void DebugSimLook(float Degrees);

	/** Visible facing of the body: yaw of the mesh root bone in world space, corrected by the mesh's own yaw offset
	 *  (equals the actor yaw when the body is not turned relative to the character). */
	float GetBodyWorldYaw() const;

	UCastingComponent* GetCasting() const { return Casting; }
	UAimingComponent* GetAiming() const { return Aiming; }
	UHealthComponent* GetHealth() const { return Health; }
	UResourcePoolComponent* GetSouls() const { return Souls; }
	UResourcePoolComponent* GetSpirit() const { return Spirit; }
	UArmyComponent* GetArmy() const { return Army; }

	// --- Spell variants (designer, 2026-12-01: the loadout of the Builds screen) ---

	/** True when this spell variant is equipped for the run (e.g. "Deathbolt.Piercing"). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Variants")
	bool HasVariant(FName VariantId) const { return EquippedVariants.Contains(VariantId); }

	const TArray<FName>& GetEquippedVariants() const { return EquippedVariants; }

	/** Equips these variants for the run and applies their lasting rules (charges, cooldowns). Called at BeginPlay
	 *  with the saved loadout; the debug command DTVariant changes it during a run. */
	void SetEquippedVariants(const TArray<FName>& VariantIds);
	UDTReapBuffComponent* GetReapBuff() const { return ReapBuff; }
	UDTOrderMarkerComponent* GetOrderMarkers() const { return OrderMarkers; }

	/** Where a Move order would send the selected group now: the ground under the crosshair, brought back within
	 *  OrderMoveRange. bOutInRange: the crosshair itself was within range (the aim ring greys out when not). */
	FVector ComputeOrderPlace(bool& bOutInRange) const;
	UDTPlayerCombatComponent* GetCombat() const { return Combat; }
	UCameraRigComponent* GetCameraRig() const { return CameraRig; }
	UActionBarComponent* GetActionBar() const { return ActionBar; }

	/** The Raise effect of the first Raise spell on the action bar (it prices raises and revives), or null. */
	const class UDTSpellEffect_Raise* FindRaiseEffect() const;
	UDecalComponent* GetCastZoneDecal() const { return CastZoneDecal; }
	UStaticMeshComponent* GetCastFormVisual() const { return CastFormVisual; }

	/** Back to the start point, alive at full health, Souls and procs reset (after a death). */
	void RespawnAtStart();

	// IGenericTeamAgentInterface: the player is team 0.
	virtual FGenericTeamId GetGenericTeamId() const override;
	const UInputMappingContext* GetRuntimeMappingContext() const { return RuntimeMappingContext; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	/** The spell variants equipped for this run. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Dark Touch|Variants")
	TArray<FName> EquippedVariants;
	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	/** Tells the casting component when the character leaves or reaches the ground (cast spells are ground only). */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

private:
	void ApplyConfig();
	/** Shows VisualBodyMesh posed from the Mesh component, or the Mesh component itself when there is none. */
	void ApplyVisualMesh();
	/** Plays ArmAuraSystem on ShownMesh (or stops it when there is no system). */
	void ApplyArmAura(USkeletalMeshComponent* ShownMesh);
	void BuildMappingContext();
	void InstallMappingContext();
	void CheckKeyboardLayout();
	void LogControls() const;

	void HandleMove(const FInputActionValue& Value);
	void HandleMoveReleased(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleJumpPressed(const FInputActionValue& Value);
	void HandleJumpReleased(const FInputActionValue& Value);
	void HandleZoom(const FInputActionValue& Value);
	void HandleToggleAimMode(const FInputActionValue& Value);
	void HandleToggleCursor(const FInputActionValue& Value);
	void HandleToggleArmyPanel(const FInputActionValue& Value);
	void HandleToggleArmyScreen(const FInputActionValue& Value);
	void HandleSlot(const FInputActionValue& Value, int32 SlotIndex);
	void HandleSelectGroup(const FInputActionValue& Value, int32 Group);
	void HandleConfirmPlacement(const FInputActionValue& Value);
	void HandleAlternateChoice(const FInputActionValue& Value);
	void BeginPlacement(USpellDefinition* Spell);
	void CancelPlacement();
	/** The Reap key: waits for a left or right click on the corpse under the crosshair. */
	void BeginChoice(USpellDefinition* Spell);
	void CancelChoice();
	/** Left (false) or right (true) click while a spell waits for a mouse choice. */
	void ConfirmChoice(bool bAlternate);
	/** Highlights the corpse a corpse spell on the bar would take now. */
	void UpdateAimedCorpse();
	/** The aim ring of the order markers while a command group is selected. */
	void UpdateOrderAim();
	/** Refuses a spell: the casting component's failure event (slot flash) and a message. */
	void RefuseSpell(USpellDefinition* Spell, FGameplayTag Reason, const FText& Message);
	void EndStun();
	void FaceAim(float DeltaSeconds, bool bSnap);
	/** Shows where the spell being cast would land and the shape it takes in the air, or hides both (null). */
	void SetCastZoneEffect(const UDTSpellEffect* Effect);
	void UpdateCastZone();
	void UpdateCastForm();

	UFUNCTION()
	void HandleDamaged(int32 Amount, AActor* DamageInstigator);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION()
	void HandleCastStarted(USpellDefinition* Spell, float CastTime);

	UFUNCTION()
	void HandleCastSucceeded(USpellDefinition* Spell);

	/** A hit pushed the cast back: the cast animation stretches so the release still lands when the spell fires. */
	UFUNCTION()
	void HandleCastPushedBack(USpellDefinition* Spell, float AmountLost, float OldElapsed, float NewElapsed);

	UFUNCTION()
	void HandleSpellFiring(USpellDefinition* Spell);

	/** Cast cancelled (movement, jump) or interrupted (stun): the upper body blends back to the locomotion. */
	UFUNCTION()
	void HandleCastEnded(USpellDefinition* Spell, FGameplayTag Reason);

	/** The body anim instance, if it is the layered one (null in a test without mesh). */
	ULayeredCharacterAnimInstance* GetBodyAnim() const;

	/** Turns the character toward the crosshair: snap (or interp) when it does not always face the camera, or
	 *  drops the turn-around (running backward) so it faces the camera = the crosshair. */
	void FaceAimForCast();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Shows VisualBodyMesh, posed from the Mesh component through VisualRetargeter. Unused when VisualBodyMesh is empty. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> VisualMesh;

	/** Plays ArmAuraSystem, attached to whichever body mesh is visible. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraComponent> ArmAura;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCastingComponent> Casting;

	/** Which spell is on which slot during play (starts from PlayerConfig's ActionBar). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UActionBarComponent> ActionBar;

	/** The zone drawn on the ground while a zone spell is being cast. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDecalComponent> CastZoneDecal;

	/** The spell taking shape in the air during its cast (it grows with the cast bar). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> CastFormVisual;

	/** The effect whose zone and form are shown now. Null = none. */
	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect> CastZoneEffect;

	/** See GetPlacingSpell. Its zone is shown in priority over the zone of a cast in progress. */
	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> PlacingSpell;

	/** The cast sound playing since the cast started (faded out if the cast is cancelled). Null when silent. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CastAudio;

	/** Fade-out of CastAudio on cancel, from the spell's effect asset. */
	float CastAudioCancelFadeOut = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAimingComponent> Aiming;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraRigComponent> CameraRig;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	/** Souls (Resource.Souls), capped by the combat config. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UResourcePoolComponent> Souls;

	/** Pays spells in Souls, runs the Splinters procs. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDTPlayerCombatComponent> Combat;

	/** Spirit (Resource.Spirit): spent on Raise, gained by Reap and on entering a section. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UResourcePoolComponent> Spirit;

	/** The raised soldiers (canon: 10 places). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UArmyComponent> Army;

	/** The world markers of the army orders and of the aimed corpse (W2-UI-12; look in PlayerConfig->OrderMarkers). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDTOrderMarkerComponent> OrderMarkers;

	/** The Reap buff on the army (soldiers heal over 10 s). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDTReapBuffComponent> ReapBuff;

	/** See GetChoiceSpell. */
	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> ChoiceSpell;

	TWeakObjectPtr<ADTEnemyCharacter> AimedCorpse;

	FTransform StartTransform;
	FTimerHandle RespawnTimer;

	/** Built at runtime from the input config, translated for the keyboard layout. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	/** Actions whose default binding needs Shift. */
	UPROPERTY(Transient)
	TSet<TObjectPtr<UInputAction>> ShiftChordedActions;

	FTimerHandle StunTimer;
	FTimerHandle LayoutCheckTimer;
	uint64 BuiltForLayoutId = 0;
	bool bStunned = false;
	bool bFacingAimForCast = false;
	/** Set by DebugHitFrom for the next hit: where the hit comes from (world direction). */
	FVector DebugHitFromDirection = FVector::ZeroVector;

	// DebugSimMove / DebugSimJump.
	void ApplyMoveInput(const FVector2D& Axis);
	void TickDebugSim(float DeltaSeconds);
	FVector2D DebugSimAxis = FVector2D::ZeroVector;
	float DebugSimMoveTimeLeft = 0.f;
	float DebugTraceTimeLeft = 0.f;
	float DebugTraceElapsed = 0.f;
	float DebugTraceNextLog = 0.f;
};
