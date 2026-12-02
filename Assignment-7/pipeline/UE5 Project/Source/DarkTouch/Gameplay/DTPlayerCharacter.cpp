#include "DTPlayerCharacter.h"
#include "DTInputConfig.h"
#include "DTKeyboardLayout.h"
#include "DTPlayerConfig.h"
#include "ActionBarComponent.h"
#include "Components/DecalComponent.h"
#include "ActionBarLayout.h"
#include "DTGameUserSettings.h"
#include "DTPlayerController.h"
#include "AimingComponent.h"
#include "CameraRigComponent.h"
#include "CastingComponent.h"
#include "CastingTags.h"
#include "DTProjectile.h"
#include "DTSpellEffect.h"
#include "DTProgressSubsystem.h"
#include "DTCombatConfig.h"
#include "DTCombatLibrary.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "ArmyComponent.h"
#include "DTEnemyCharacter.h"
#include "DTReapBuffComponent.h"
#include "DTOrderMarkerComponent.h"
#include "DTOrderMarkerStyle.h"
#include "DTSpellEffect_Corpse.h"
#include "DTSpellEffect_Swap.h"
#include "DTSpellEffect_Rot.h"
#include "DTSpellEffect_Frenzy.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "ClassicCharacterMovementComponent.h"
#include "HealthComponent.h"
#include "EngineUtils.h"
#include "LayeredCharacterAnimInstance.h"
#include "DTVisualMesh.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerMappableKeySettings.h"
#include "TimerManager.h"
#include "UObject/Package.h"
#include "UserSettings/EnhancedInputUserSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTPlayer, Log, All);

ADTPlayerCharacter::ADTPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UClassicCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	// The order bar (W2-UI-11), provisional keys: Attack on A, Protect on E, Move on R.
	const EArmyOrder DefaultOrders[] = { EArmyOrder::Attack, EArmyOrder::Protect, EArmyOrder::Move };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(DefaultOrders); ++Index)
	{
		FDTOrderSlot& OrderSlot = OrderSlots.AddDefaulted_GetRef();
		OrderSlot.Order = DefaultOrders[Index];
		OrderSlot.SlotIndex = Index;
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	VisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(GetMesh());
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ArmAura = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ArmAura"));
	ArmAura->SetupAttachment(VisualMesh);
	ArmAura->SetAutoActivate(false);

	Casting = CreateDefaultSubobject<UCastingComponent>(TEXT("Casting"));
	Aiming = CreateDefaultSubobject<UAimingComponent>(TEXT("Aiming"));
	ActionBar = CreateDefaultSubobject<UActionBarComponent>(TEXT("ActionBar"));

	// The zone stays on the ground where the spell is aimed: it does not follow the character, and projects downward.
	CastZoneDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("CastZoneDecal"));
	CastZoneDecal->SetupAttachment(GetRootComponent());
	CastZoneDecal->SetUsingAbsoluteLocation(true);
	CastZoneDecal->SetUsingAbsoluteRotation(true);
	CastZoneDecal->SetUsingAbsoluteScale(true);
	CastZoneDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	CastZoneDecal->SetVisibility(false);

	CastFormVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CastFormVisual"));
	CastFormVisual->SetupAttachment(GetRootComponent());
	CastFormVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CastFormVisual->SetCastShadow(false);
	CastFormVisual->SetVisibility(false);

	CameraRig =CreateDefaultSubobject<UCameraRigComponent>(TEXT("CameraRig"));
	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Souls = CreateDefaultSubobject<UResourcePoolComponent>(TEXT("Souls"));
	Souls->ResourceTag = DTGameplayTags::Resource_Souls;
	Combat = CreateDefaultSubobject<UDTPlayerCombatComponent>(TEXT("Combat"));
	Spirit = CreateDefaultSubobject<UResourcePoolComponent>(TEXT("Spirit"));
	Spirit->ResourceTag = DTGameplayTags::Resource_Spirit;
	Army = CreateDefaultSubobject<UArmyComponent>(TEXT("Army"));
	OrderMarkers = CreateDefaultSubobject<UDTOrderMarkerComponent>(TEXT("OrderMarkers"));
	ReapBuff = CreateDefaultSubobject<UDTReapBuffComponent>(TEXT("ReapBuff"));

	// The mouse always turns the camera; the character follows it (canon). ApplyConfig can switch this.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = false;
	}
}

void ADTPlayerCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && BodyMesh)
	{
		MeshComp->SetSkeletalMeshAsset(BodyMesh);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	ApplyVisualMesh();
}

void ADTPlayerCharacter::ApplyVisualMesh()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !VisualMesh)
	{
		return;
	}
	const bool bUseVisual = VisualBodyMesh != nullptr;
	if (bUseVisual && !VisualRetargeter)
	{
		UE_LOG(LogDTPlayer, Error, TEXT("%s has a VisualBodyMesh but no VisualRetargeter: the body mesh is shown instead."), *GetName());
	}
	// After the mesh is set: the aura samples the bones of the mesh the player sees.
	const bool bRetarget = FDTVisualMesh::Apply(MeshComp, VisualMesh, VisualBodyMesh, VisualRetargeter);
	ApplyArmAura(bRetarget ? VisualMesh.Get() : MeshComp);
}

void ADTPlayerCharacter::ApplyArmAura(USkeletalMeshComponent* ShownMesh)
{
	if (!ArmAura)
	{
		return;
	}
	if (!ArmAuraSystem || !ShownMesh)
	{
		ArmAura->Deactivate();
		ArmAura->SetAsset(nullptr);
		return;
	}
	// The system's skeletal mesh sampling uses its attach parent (the mesh the player sees); attached to the arm bone,
	// its local-space emitters follow the arm.
	const FName Socket = ShownMesh->DoesSocketExist(ArmAuraAttachBone) ? ArmAuraAttachBone : NAME_None;
	if (ArmAura->GetAttachParent() != ShownMesh || ArmAura->GetAttachSocketName() != Socket)
	{
		ArmAura->AttachToComponent(ShownMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	}
	if (ArmAura->GetAsset() != ArmAuraSystem)
	{
		ArmAura->SetAsset(ArmAuraSystem);
	}
	if (!ArmAura->IsActive())
	{
		ArmAura->Activate(true);
	}
}

void ADTPlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	ApplyConfig();
}

void ADTPlayerCharacter::ApplyConfig()
{
	if (!PlayerConfig)
	{
		UE_LOG(LogDTPlayer, Error, TEXT("%s has no PlayerConfig: assign DA_PlayerConfig in the Blueprint."), *GetName());
		return;
	}

	if (Casting) { Casting->Config = PlayerConfig->Casting; }
	if (ActionBar) { ActionBar->InitFromLayout(PlayerConfig->ActionBar); }
	if (Aiming) { Aiming->Config = PlayerConfig->Aiming; }
	if (Health) { Health->Config = PlayerConfig->Health; }
	if (Combat)
	{
		Combat->Config = PlayerConfig->Combat;
		Combat->Setup(Souls, Casting, Spirit);
	}
	if (OrderMarkers)
	{
		OrderMarkers->Style = PlayerConfig->OrderMarkers;
	}
	if (Army && PlayerConfig->Combat)
	{
		Army->MaxMembers = PlayerConfig->Combat->ArmySize;
	}
	if (CameraRig)
	{
		CameraRig->Config = PlayerConfig->Camera;
		CameraRig->SetSpringArm(CameraBoom);
	}

	bUseControllerRotationYaw = PlayerConfig->bAlwaysFaceCamera;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = !PlayerConfig->bAlwaysFaceCamera;
		// Ground: WoW-style instant start, stop and turn.
		Move->MaxWalkSpeed = PlayerConfig->MaxWalkSpeed;
		Move->MaxAcceleration = PlayerConfig->MaxAcceleration;
		Move->BrakingDecelerationWalking = PlayerConfig->BrakingDecelerationWalking;
		Move->GroundFriction = PlayerConfig->GroundFriction;
		// A separate braking friction would also brake in the air (it replaces FallingLateralFriction there).
		Move->bUseSeparateBrakingFriction = false;

		// Air: WoW gravity and jump, trajectory locked at take-off.
		Move->JumpZVelocity = PlayerConfig->JumpZVelocity;
		Move->GravityScale = PlayerConfig->GravityScale;
		Move->AirControl = PlayerConfig->AirControl;
		Move->AirControlBoostMultiplier = PlayerConfig->AirControlBoostMultiplier;
		Move->FallingLateralFriction = PlayerConfig->FallingLateralFriction;
		Move->BrakingDecelerationFalling = PlayerConfig->BrakingDecelerationFalling;

		if (UClassicCharacterMovementComponent* Classic = Cast<UClassicCharacterMovementComponent>(Move))
		{
			Classic->BackpedalSpeed = PlayerConfig->BackpedalSpeed;
			Classic->TerminalFallSpeed = PlayerConfig->TerminalFallSpeed;
			Classic->bTurnToRunBackward = PlayerConfig->bTurnToRunBackward;
			Classic->TurnAroundAngle = PlayerConfig->TurnAroundAngle;
			Classic->TurnAroundRotationRate = PlayerConfig->TurnAroundRotationRate;
		}
		else
		{
			UE_LOG(LogDTPlayer, Error, TEXT("%s: movement component is not a UClassicCharacterMovementComponent, backpedal, turn-around and terminal fall speed are not applied."), *GetName());
		}
	}
}

void ADTPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisualMesh();
	StartTransform = GetActorTransform();

	if (Health)
	{
		Health->OnDamaged.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleDamaged);
		Health->OnDeath.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleDeath);
	}
	if (Casting)
	{
		Casting->OnCastStarted.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleCastStarted);
		Casting->OnCastSucceeded.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleCastSucceeded);
		Casting->OnCastPushedBack.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleCastPushedBack);
		Casting->OnSpellFiring.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleSpellFiring);
		Casting->OnCastCancelled.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleCastEnded);
		Casting->OnCastInterrupted.AddUniqueDynamic(this, &ADTPlayerCharacter::HandleCastEnded);
	}
	// The variants equipped on the Builds screen, kept between runs.
	if (const UDTProgressSubsystem* Progress = UDTProgressSubsystem::Get(this))
	{
		SetEquippedVariants(Progress->GetVariants().Equipped);
	}
}

void ADTPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickDebugSim(DeltaSeconds);

	// When the character does not always face the camera, it keeps facing the crosshair during a cast.
	if (PlayerConfig && !PlayerConfig->bAlwaysFaceCamera && Casting && Casting->IsCasting())
	{
		FaceAim(DeltaSeconds, false);
	}
	UpdateCastZone();
	UpdateCastForm();
	UpdateAimedCorpse();
	UpdateOrderAim();
}

const UDTSpellEffect_Raise* ADTPlayerCharacter::FindRaiseEffect() const
{
	if (!ActionBar)
	{
		return nullptr;
	}
	for (int32 Index = 0; Index < ActionBar->GetNumSlots(); ++Index)
	{
		const USpellDefinition* Spell = ActionBar->GetSpellInSlot(Index);
		if (const UDTSpellEffect_Raise* Raise = Spell ? Cast<UDTSpellEffect_Raise>(Spell->Effect) : nullptr)
		{
			return Raise;
		}
	}
	return nullptr;
}

FVector ADTPlayerCharacter::ComputeOrderPlace(bool& bOutInRange) const
{
	FVector Aimed = GetActorLocation() + GetActorForwardVector() * OrderMoveRange;
	if (Aiming)
	{
		Aimed = Aiming->ComputeAim().AimPoint;
	}
	// Brought back within OrderMoveRange, then onto the ground below.
	FVector Offset = Aimed - GetActorLocation();
	Offset.Z = 0.f;
	bOutInRange = Offset.Size() <= OrderMoveRange;
	if (!bOutInRange)
	{
		Aimed = GetActorLocation() + Offset.GetSafeNormal() * OrderMoveRange + FVector(0.f, 0.f, Aimed.Z - GetActorLocation().Z);
	}
	// A crosshair on a wall: step back off its face, so the place is the ground at its foot, not its top.
	Aimed -= Offset.GetSafeNormal() * OrderWallStepBack;
	return UDTCombatLibrary::FindGroundBelow(GetWorld(), Aimed, this);
}

void ADTPlayerCharacter::UpdateOrderAim()
{
	if (!OrderMarkers)
	{
		return;
	}
	const int32 Group = Army ? Army->GetSelectedGroup() : INDEX_NONE;
	if (Group == INDEX_NONE || !OrderMarkers->Style)
	{
		OrderMarkers->UpdateAim(INDEX_NONE, FVector::ZeroVector, FVector::ZeroVector, false);
		return;
	}
	bool bInRange = true;
	const FVector Place = ComputeOrderPlace(bInRange);
	// An enemy under the crosshair: the ring goes under it (Attack would take it).
	FVector Ground = Place;
	if (const AActor* Enemy = UDTCombatLibrary::FindAimedEnemy(this, OrderAimRange, OrderAimAngle, OrderAimRadius))
	{
		Ground = UDTCombatLibrary::FindGroundBelow(GetWorld(), Enemy->GetActorLocation(), Enemy);
		bInRange = true;
	}
	const USkeletalMeshComponent* Body = UDTCombatLibrary::FindVisibleBody(this);
	const FName HandBone = OrderMarkers->Style->HandBone;
	const FVector Hand = Body && Body->DoesSocketExist(HandBone) ? Body->GetSocketLocation(HandBone) : GetActorLocation();
	OrderMarkers->UpdateAim(Group, Ground, Hand, bInRange);
}

ADTEnemyCharacter* ADTPlayerCharacter::GetAimedCorpse() const
{
	return AimedCorpse.Get();
}

void ADTPlayerCharacter::UpdateAimedCorpse()
{
	// The corpse the first corpse spell on the bar would take (Raise and Reap share their range).
	ADTEnemyCharacter* Found = nullptr;
	const UDTSpellEffect_Raise* Raise = nullptr;
	if (ActionBar)
	{
		for (int32 Index = 0; Index < ActionBar->GetNumSlots(); ++Index)
		{
			const USpellDefinition* Spell = ActionBar->GetSpellInSlot(Index);
			const UDTSpellEffect_Corpse* Effect = Spell ? Cast<UDTSpellEffect_Corpse>(Spell->Effect) : nullptr;
			if (!Effect)
			{
				continue;
			}
			if (!Found)
			{
				Found = Effect->FindCorpse(this);
			}
			if (!Raise)
			{
				Raise = Cast<UDTSpellEffect_Raise>(Effect);
			}
		}
	}
	ADTEnemyCharacter* Previous = AimedCorpse.Get();
	if (OrderMarkers)
	{
		OrderMarkers->SetAimedCorpse(Found);
	}
	if (Previous == Found)
	{
		return;
	}
	if (Previous)
	{
		Previous->SetAimedAsCorpse(false);
	}
	if (Found)
	{
		// Its widget shows what Raise would cost the player on it (grades and revive included).
		Found->SetAimedAsCorpse(true, Raise ? Raise->GetCostLine(this, Found) : FText::GetEmpty());
	}
	AimedCorpse = Found;
}

void ADTPlayerCharacter::RefuseSpell(USpellDefinition* Spell, FGameplayTag Reason, const FText& Message)
{
	if (Casting && Spell)
	{
		Casting->OnCastFailed.Broadcast(Spell, Reason);
	}
	UE_LOG(LogDTPlayer, Log, TEXT("%s refused (%s): %s"), *GetNameSafe(Spell), *Reason.ToString(), *Message.ToString());
	if (!Message.IsEmpty())
	{
		OnPlayerMessage.Broadcast(Message, /*bError*/ true);
	}
}

bool ADTPlayerCharacter::CastOnAimedCorpse(USpellDefinition* Spell)
{
	const UDTSpellEffect_Corpse* Effect = Spell ? Cast<UDTSpellEffect_Corpse>(Spell->Effect) : nullptr;
	const bool bDead = Health && Health->IsDead();
	if (!Effect || !Casting || !Combat || bStunned || bDead)
	{
		return false;
	}
	ADTEnemyCharacter* Corpse = Effect->FindCorpse(this);
	FGameplayTag Reason;
	FText Message;
	if (!Effect->CanTake(this, Corpse, Reason, Message))
	{
		RefuseSpell(Spell, Reason, Message);
		return false;
	}
	// The corpse is locked for the cast: the effect takes it when the spell fires.
	Combat->SetSpellTarget(Corpse);
	FGameplayTag FailReason;
	return Casting->TryCast(Spell, FailReason) != ECastAttemptResult::Failed;
}

bool ADTPlayerCharacter::CastOnAimedSoldier(USpellDefinition* Spell)
{
	const UDTSpellEffect_OnSoldier* Effect = Spell ? Cast<UDTSpellEffect_OnSoldier>(Spell->Effect) : nullptr;
	const bool bDead = Health && Health->IsDead();
	if (!Effect || !Casting || !Combat || bStunned || bDead)
	{
		return false;
	}
	ADTEnemyCharacter* Soldier = Effect->FindSoldier(this);
	FGameplayTag Reason;
	FText Message;
	if (!Effect->CanTake(this, Soldier, Reason, Message))
	{
		RefuseSpell(Spell, Reason, Message);
		return false;
	}
	// The soldier is locked for the cast: the effect takes it when the spell fires.
	Combat->SetSpellTarget(Soldier);
	FGameplayTag FailReason;
	return Casting->TryCast(Spell, FailReason) != ECastAttemptResult::Failed;
}

void ADTPlayerCharacter::BeginChoice(USpellDefinition* Spell)
{
	const UDTSpellEffect_ReapChoice* Choice = Spell ? Cast<UDTSpellEffect_ReapChoice>(Spell->Effect) : nullptr;
	const bool bDead = Health && Health->IsDead();
	if (!Choice || bStunned || bDead)
	{
		return;
	}
	// Canon: Reap is aimed at a corpse; with none under the crosshair, nothing to choose.
	FGameplayTag Reason;
	FText Message;
	if (!Choice->CanTake(this, Choice->FindCorpse(this), Reason, Message))
	{
		RefuseSpell(Spell, Reason, Message);
		return;
	}
	ChoiceSpell = Spell;
	OnChoiceChanged.Broadcast(ChoiceSpell);
	if (!Choice->PromptText.IsEmpty())
	{
		OnPlayerMessage.Broadcast(Choice->PromptText, /*bError*/ false);
	}
}

void ADTPlayerCharacter::CancelChoice()
{
	if (ChoiceSpell)
	{
		ChoiceSpell = nullptr;
		OnChoiceChanged.Broadcast(nullptr);
	}
}

void ADTPlayerCharacter::ConfirmChoice(bool bAlternate)
{
	const UDTSpellEffect_ReapChoice* Choice = ChoiceSpell ? Cast<UDTSpellEffect_ReapChoice>(ChoiceSpell->Effect) : nullptr;
	if (!Choice)
	{
		CancelChoice();
		return;
	}
	USpellDefinition* Picked = bAlternate ? Choice->RightClickSpell.Get() : Choice->LeftClickSpell.Get();
	if (!Picked)
	{
		UE_LOG(LogDTPlayer, Error, TEXT("%s has no %s click spell."), *GetNameSafe(ChoiceSpell), bAlternate ? TEXT("right") : TEXT("left"));
		CancelChoice();
		return;
	}
	// The choice ends once a click went through; a refused one (GCD, no corpse) keeps it waiting.
	if (CastOnAimedCorpse(Picked))
	{
		CancelChoice();
	}
}

void ADTPlayerCharacter::ConfirmAlternateChoice()
{
	if (ChoiceSpell)
	{
		ConfirmChoice(/*bAlternate*/ true);
	}
}

void ADTPlayerCharacter::HandleAlternateChoice(const FInputActionValue& Value)
{
	ConfirmAlternateChoice();
}

void ADTPlayerCharacter::DebugGiveSpirit(int32 Amount)
{
	if (!Spirit)
	{
		return;
	}
	if (Amount >= 0)
	{
		Spirit->Add(Amount);
	}
	else
	{
		Spirit->SetValue(FMath::Max(0, Spirit->GetValue() + Amount));
	}
	UE_LOG(LogDTPlayer, Log, TEXT("Spirit: %d / %d"), Spirit->GetValue(), Spirit->GetMaxValue());
}

void ADTPlayerCharacter::SetCastZoneEffect(const UDTSpellEffect* Effect)
{
	CastZoneEffect = Effect;
	UpdateCastZone();
	UpdateCastForm();
}

void ADTPlayerCharacter::UpdateCastForm()
{
	if (!CastFormVisual)
	{
		return;
	}
	FDTCastForm Form;
	if (!CastZoneEffect || !CastZoneEffect->GetCastForm(this, Form))
	{
		CastFormVisual->SetVisibility(false);
		return;
	}
	if (CastFormVisual->GetStaticMesh() != Form.Mesh)
	{
		CastFormVisual->SetStaticMesh(Form.Mesh);
	}
	if (Form.Material && CastFormVisual->GetMaterial(0) != Form.Material)
	{
		CastFormVisual->SetMaterial(0, Form.Material);
	}
	// A cast pushed back by a hit visibly loses ground. Never exactly 0: a null scale cannot be transformed.
	const float Progress = FMath::Max(Casting ? Casting->GetCastProgress() : 1.f, UE_KINDA_SMALL_NUMBER);
	CastFormVisual->SetWorldLocationAndRotation(Form.Location, Form.Rotation);
	CastFormVisual->SetWorldScale3D(Form.Scale * Progress);
	CastFormVisual->SetVisibility(true);
}

void ADTPlayerCharacter::UpdateCastZone()
{
	if (!CastZoneDecal)
	{
		return;
	}
	const UDTSpellEffect* Placing = PlacingSpell ? Cast<UDTSpellEffect>(PlacingSpell->Effect) : nullptr;
	const UDTSpellEffect* Shown = Placing ? Placing : CastZoneEffect.Get();
	FDTCastZone Zone;
	if (!Shown || !Shown->GetCastZone(this, Zone))
	{
		CastZoneDecal->SetVisibility(false);
		return;
	}
	const FVector Size(Zone.ProjectionDepth, Zone.Radius, Zone.Radius);
	if (!CastZoneDecal->DecalSize.Equals(Size))
	{
		CastZoneDecal->DecalSize = Size;
		CastZoneDecal->MarkRenderStateDirty();
	}
	if (CastZoneDecal->GetDecalMaterial() != Zone.Material)
	{
		CastZoneDecal->SetDecalMaterial(Zone.Material);
	}
	CastZoneDecal->SetWorldLocation(Zone.Center);
	CastZoneDecal->SetVisibility(true);
}

void ADTPlayerCharacter::FaceAim(float DeltaSeconds, bool bSnap)
{
	const AController* PC = GetController();
	if (!PC || !PlayerConfig)
	{
		return;
	}
	const FRotator Target(0.f, PC->GetControlRotation().Yaw, 0.f);
	const FRotator NewRotation = bSnap || PlayerConfig->FaceAimInterpSpeed <= 0.f
		? Target
		: FMath::RInterpTo(GetActorRotation(), Target, DeltaSeconds, PlayerConfig->FaceAimInterpSpeed);
	SetActorRotation(NewRotation);
}

void ADTPlayerCharacter::FaceAimForCast()
{
	if (!PlayerConfig)
	{
		return;
	}
	if (!PlayerConfig->bAlwaysFaceCamera)
	{
		FaceAim(0.f, true);
		return;
	}
	// Canon: the character turns toward the aim to cast. Running backward it faces its movement, so it faces the
	// camera (= the crosshair) at once to fire, then turns back toward its movement if the key is still held.
	UClassicCharacterMovementComponent* Classic = Cast<UClassicCharacterMovementComponent>(GetCharacterMovement());
	if (Classic && Classic->IsOverridingViewFacing())
	{
		Classic->SnapFacingToView();
	}
}

void ADTPlayerCharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	const UClassicCharacterMovementComponent* Classic = Cast<UClassicCharacterMovementComponent>(GetCharacterMovement());
	if (Classic && Classic->IsOverridingViewFacing())
	{
		NewControlRotation.Yaw = GetActorRotation().Yaw;
	}
	Super::FaceRotation(NewControlRotation, DeltaTime);
}

void ADTPlayerCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Casting && Move)
	{
		// Rule (designer 2026-11-03): a cast spell is cast on the ground only, never while jumping or falling.
		Casting->SetAirborne(Move->IsFalling());
	}
}

ULayeredCharacterAnimInstance* ADTPlayerCharacter::GetBodyAnim() const
{
	const USkeletalMeshComponent* MeshComp = GetMesh();
	return MeshComp ? Cast<ULayeredCharacterAnimInstance>(MeshComp->GetAnimInstance()) : nullptr;
}

void ADTPlayerCharacter::HandleCastStarted(USpellDefinition* Spell, float CastTime)
{
	FaceAimForCast();
	// The animation follows the casting component; it never drives the cast timing.
	if (ULayeredCharacterAnimInstance* Anim = GetBodyAnim())
	{
		Anim->PlayCast(CastTime);
	}
	// The cast sound starts with the incantation (W1-SND-01); instant spells play it when they fire.
	if (IsValid(CastAudio))
	{
		CastAudio->Stop();
		CastAudio = nullptr;
	}
	const UDTSpellEffect* Effect = Spell ? Cast<UDTSpellEffect>(Spell->Effect) : nullptr;
	SetCastZoneEffect(Effect);
	if (Effect && !UDTSpellEffect::PlaysCastSoundOnFire(Spell))
	{
		if (USoundBase* Sound = ADTProjectile::PickRandomSound(Effect->CastSounds))
		{
			CastAudio = UGameplayStatics::SpawnSoundAttached(Sound, GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, Effect->CastVolume);
			CastAudioCancelFadeOut = Effect->CastSoundCancelFadeOut;
		}
	}
}

void ADTPlayerCharacter::HandleCastPushedBack(USpellDefinition* Spell, float AmountLost, float OldElapsed, float NewElapsed)
{
	ULayeredCharacterAnimInstance* Anim = GetBodyAnim();
	if (Anim && Casting)
	{
		Anim->SyncCastRemaining(Casting->GetCastRemaining());
	}
}

void ADTPlayerCharacter::HandleCastEnded(USpellDefinition* Spell, FGameplayTag Reason)
{
	SetCastZoneEffect(nullptr);
	if (ULayeredCharacterAnimInstance* Anim = GetBodyAnim())
	{
		Anim->StopUpperBody();
	}
	if (IsValid(CastAudio))
	{
		CastAudio->FadeOut(CastAudioCancelFadeOut, 0.f);
		CastAudio = nullptr;
	}
}

void ADTPlayerCharacter::HandleSpellFiring(USpellDefinition* Spell)
{
	// Before the effect runs, so the spell leaves the hand toward the crosshair.
	FaceAimForCast();
}

void ADTPlayerCharacter::HandleCastSucceeded(USpellDefinition* Spell)
{
	SetCastZoneEffect(nullptr);
	if (ULayeredCharacterAnimInstance* Anim = GetBodyAnim())
	{
		Anim->PlayCastRelease();
	}
	// The cast sound plays to its end through the release.
	CastAudio = nullptr;
	if (PlayerConfig && !PlayerConfig->bAlwaysFaceCamera)
	{
		FaceAim(0.f, true);
	}
}

// --- Input ---

UInputMappingContext* ADTPlayerCharacter::BuildMappingContextForLayout(UObject* Outer, const UDTInputConfig* Input, EDTKeyboardLayoutMode Mode, TSet<TObjectPtr<UInputAction>>& OutShiftChordedActions)
{
	OutShiftChordedActions.Reset();
	if (!Input)
	{
		return nullptr;
	}

	UInputMappingContext* Context = NewObject<UInputMappingContext>(Outer ? Outer : GetTransientPackage(), NAME_None, RF_Transient);

	for (const FDTKeyBinding& Binding : Input->Bindings)
	{
		if (!Binding.Action || !Binding.Key.IsValid())
		{
			UE_LOG(LogDTPlayer, Warning, TEXT("Input binding '%s' has no action or no key, skipped."), *Binding.MappingName.ToString());
			continue;
		}

		// The key the engine really sends for this physical position on the layout (AZERTY: W -> Z, 3 -> Quote).
		const FKey Key = Binding.bPhysicalPosition ? DTKeyboardLayout::TranslatePhysicalKey(Binding.Key, Mode) : Binding.Key;
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Binding.Action, Key);

		switch (Binding.Shape)
		{
		case EDTBindingShape::Negate:
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
			break;
		case EDTBindingShape::ToY:
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
			break;
		case EDTBindingShape::ToNegativeY:
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
			break;
		case EDTBindingShape::NegateY:
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
			Negate->bX = false;
			Negate->bY = true;
			Negate->bZ = false;
			Mapping.Modifiers.Add(Negate);
			break;
		}
		case EDTBindingShape::None:
		default:
			break;
		}

		if (Binding.bWithShift)
		{
			if (Input->ShiftModifierAction)
			{
				UInputTriggerChordAction* Chord = NewObject<UInputTriggerChordAction>(Context);
				Chord->ChordAction = Input->ShiftModifierAction;
				Mapping.Triggers.Add(Chord);
				OutShiftChordedActions.Add(Binding.Action);
			}
			else
			{
				UE_LOG(LogDTPlayer, Warning, TEXT("Binding '%s' needs Shift but the input config has no ShiftModifierAction."), *Binding.MappingName.ToString());
			}
		}
		if (Binding.bWithCtrl)
		{
			if (Input->CtrlModifierAction)
			{
				UInputTriggerChordAction* Chord = NewObject<UInputTriggerChordAction>(Context);
				Chord->ChordAction = Input->CtrlModifierAction;
				Mapping.Triggers.Add(Chord);
			}
			else
			{
				UE_LOG(LogDTPlayer, Warning, TEXT("Binding '%s' needs Ctrl but the input config has no CtrlModifierAction."), *Binding.MappingName.ToString());
			}
		}

		if (!Binding.MappingName.IsNone())
		{
			UPlayerMappableKeySettings* KeySettings = NewObject<UPlayerMappableKeySettings>(Context);
			KeySettings->Name = Binding.MappingName;
			KeySettings->DisplayName = Binding.DisplayName;
			// These two members are protected (meant for the IMC editor); set them through reflection.
			const UScriptStruct* MappingStruct = FEnhancedActionKeyMapping::StaticStruct();
			const FEnumProperty* BehaviorProp = CastField<FEnumProperty>(MappingStruct->FindPropertyByName(TEXT("SettingBehavior")));
			const FObjectPropertyBase* SettingsProp = CastField<FObjectPropertyBase>(MappingStruct->FindPropertyByName(TEXT("PlayerMappableKeySettings")));
			if (BehaviorProp && SettingsProp)
			{
				BehaviorProp->GetUnderlyingProperty()->SetIntPropertyValue(BehaviorProp->ContainerPtrToValuePtr<void>(&Mapping), static_cast<int64>(EPlayerMappableKeySettingBehaviors::OverrideSettings));
				SettingsProp->SetObjectPropertyValue(SettingsProp->ContainerPtrToValuePtr<void>(&Mapping), KeySettings);
			}
			else
			{
				UE_LOG(LogDTPlayer, Warning, TEXT("Could not mark binding '%s' as player-mappable (engine struct changed)."), *Binding.MappingName.ToString());
			}
		}
	}
	return Context;
}

void ADTPlayerCharacter::BuildMappingContext()
{
	const UDTInputConfig* Input = PlayerConfig ? PlayerConfig->Input.Get() : nullptr;
	if (!Input)
	{
		UE_LOG(LogDTPlayer, Error, TEXT("%s: no input config in PlayerConfig, the player has no controls."), *GetName());
		return;
	}
	BuiltForLayoutId = DTKeyboardLayout::GetActiveLayoutId();
	RuntimeMappingContext = BuildMappingContextForLayout(this, Input, Input->LayoutMode, ShiftChordedActions);
	LogControls();
}

void ADTPlayerCharacter::LogControls() const
{
	const UDTInputConfig* Input = PlayerConfig ? PlayerConfig->Input.Get() : nullptr;
	if (!Input || !RuntimeMappingContext)
	{
		return;
	}
	TArray<FString> Keys;
	for (const FEnhancedActionKeyMapping& Mapping : RuntimeMappingContext->GetMappings())
	{
		if (Mapping.IsPlayerMappable())
		{
			Keys.Add(FString::Printf(TEXT("%s=%s"), *Mapping.GetMappingName().ToString(), *Mapping.Key.ToString()));
		}
	}
	UE_LOG(LogDTPlayer, Log, TEXT("Controls built for keyboard layout %s (%d bindings): %s"), *DTKeyboardLayout::DescribeLayout(Input->LayoutMode), Input->Bindings.Num(), *FString::Join(Keys, TEXT(", ")));
}

void ADTPlayerCharacter::InstallMappingContext()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	if (!Subsystem || !RuntimeMappingContext)
	{
		return;
	}
	if (UEnhancedInputUserSettings* UserSettings = Subsystem->GetUserSettings())
	{
		UserSettings->RegisterInputMappingContext(RuntimeMappingContext);
	}
	Subsystem->AddMappingContext(RuntimeMappingContext, 0);
}

void ADTPlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	GetWorldTimerManager().ClearTimer(LayoutCheckTimer);
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (!ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		return;
	}
	if (!RuntimeMappingContext)
	{
		BuildMappingContext();
	}
	InstallMappingContext();
	OnControlsRebuilt.Broadcast();

	// Auto layout: follow the player's keyboard layout while playing (Alt+Shift / Win+Space).
	const UDTInputConfig* Input = PlayerConfig ? PlayerConfig->Input.Get() : nullptr;
	if (Input && Input->LayoutMode == EDTKeyboardLayoutMode::Auto && Input->LayoutCheckInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(LayoutCheckTimer, this, &ADTPlayerCharacter::CheckKeyboardLayout, Input->LayoutCheckInterval, true);
	}
}

void ADTPlayerCharacter::CheckKeyboardLayout()
{
	if (DTKeyboardLayout::GetActiveLayoutId() != BuiltForLayoutId)
	{
		RefreshControlsForKeyboardLayout();
	}
}

void ADTPlayerCharacter::RefreshControlsForKeyboardLayout()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	if (!Subsystem)
	{
		return;
	}
	UEnhancedInputUserSettings* UserSettings = Subsystem->GetUserSettings();

	// Default keys of the old layout, by mapping name, to tell player rebinds apart from defaults.
	UInputMappingContext* OldContext = RuntimeMappingContext;
	TMap<FName, FKey> OldDefaults;
	if (OldContext)
	{
		for (const FEnhancedActionKeyMapping& Mapping : OldContext->GetMappings())
		{
			if (Mapping.IsPlayerMappable())
			{
				OldDefaults.Add(Mapping.GetMappingName(), Mapping.Key);
			}
		}
		Subsystem->RemoveMappingContext(OldContext);
		if (UserSettings)
		{
			UserSettings->UnregisterInputMappingContext(OldContext);
		}
	}

	BuildMappingContext();
	InstallMappingContext();

	// Registering the new context moved each default key to the new layout, but a key still on the OLD default
	// would now look "rebound by the player". Move those to the new default; real rebinds are left alone.
	if (UserSettings && RuntimeMappingContext)
	{
		for (const FEnhancedActionKeyMapping& Mapping : RuntimeMappingContext->GetMappings())
		{
			if (!Mapping.IsPlayerMappable())
			{
				continue;
			}
			const FName Name = Mapping.GetMappingName();
			const FKey* OldKey = OldDefaults.Find(Name);
			const FPlayerKeyMapping* PlayerMapping = UserSettings->FindCurrentMappingForSlot(Name, EPlayerMappableKeySlot::First);
			if (OldKey && PlayerMapping && *OldKey != Mapping.Key && PlayerMapping->GetCurrentKey() == *OldKey)
			{
				FMapPlayerKeyArgs Args;
				Args.MappingName = Name;
				Args.Slot = EPlayerMappableKeySlot::First;
				Args.HardwareDeviceId = PlayerMapping->GetHardwareDeviceId().HardwareDeviceIdentifier;
				Args.NewKey = Mapping.Key;
				FGameplayTagContainer FailureReason;
				UserSettings->MapPlayerKey(Args, FailureReason);
				if (!FailureReason.IsEmpty())
				{
					UE_LOG(LogDTPlayer, Warning, TEXT("Could not move '%s' to the new layout key %s: %s"), *Name.ToString(), *Mapping.Key.ToString(), *FailureReason.ToStringSimple());
				}
			}
		}
		UserSettings->ApplySettings();
	}
	Subsystem->RequestRebuildControlMappings();
	OnControlsRebuilt.Broadcast();
}

FText ADTPlayerCharacter::GetKeycapLabel(FKey Key) const
{
	const UDTInputConfig* Input = PlayerConfig ? PlayerConfig->Input.Get() : nullptr;
	return DTKeyboardLayout::GetKeycapLabel(Key, Input ? Input->LayoutMode : EDTKeyboardLayoutMode::Auto);
}

void ADTPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const UDTInputConfig* Input = PlayerConfig ? PlayerConfig->Input.Get() : nullptr;
	if (!EIC || !Input)
	{
		UE_LOG(LogDTPlayer, Error, TEXT("%s: needs an Enhanced Input component and an input config."), *GetName());
		return;
	}

	if (Input->MoveAction)
	{
		EIC->BindAction(Input->MoveAction, ETriggerEvent::Triggered, this, &ADTPlayerCharacter::HandleMove);
		EIC->BindAction(Input->MoveAction, ETriggerEvent::Completed, this, &ADTPlayerCharacter::HandleMoveReleased);
		EIC->BindAction(Input->MoveAction, ETriggerEvent::Canceled, this, &ADTPlayerCharacter::HandleMoveReleased);
	}
	if (Input->LookAction)
	{
		EIC->BindAction(Input->LookAction, ETriggerEvent::Triggered, this, &ADTPlayerCharacter::HandleLook);
	}
	if (Input->JumpAction)
	{
		EIC->BindAction(Input->JumpAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleJumpPressed);
		EIC->BindAction(Input->JumpAction, ETriggerEvent::Completed, this, &ADTPlayerCharacter::HandleJumpReleased);
	}
	if (Input->ZoomAction)
	{
		EIC->BindAction(Input->ZoomAction, ETriggerEvent::Triggered, this, &ADTPlayerCharacter::HandleZoom);
	}
	if (Input->ToggleAimModeAction)
	{
		EIC->BindAction(Input->ToggleAimModeAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleToggleAimMode);
	}
	if (Input->ToggleCursorAction)
	{
		EIC->BindAction(Input->ToggleCursorAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleToggleCursor);
	}
	if (Input->ToggleArmyPanelAction)
	{
		EIC->BindAction(Input->ToggleArmyPanelAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleToggleArmyPanel);
	}
	if (Input->ToggleArmyScreenAction)
	{
		EIC->BindAction(Input->ToggleArmyScreenAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleToggleArmyScreen);
	}
	if (Input->ConfirmPlacementAction)
	{
		EIC->BindAction(Input->ConfirmPlacementAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleConfirmPlacement);
	}
	if (Input->AlternateChoiceAction)
	{
		EIC->BindAction(Input->AlternateChoiceAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleAlternateChoice);
	}
	for (int32 Index = 0; Index < Input->SlotActions.Num(); ++Index)
	{
		if (const UInputAction* SlotAction = Input->SlotActions[Index])
		{
			EIC->BindAction(SlotAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleSlot, Index);
		}
	}
	for (int32 Group = 0; Group < Input->SelectGroupActions.Num(); ++Group)
	{
		if (const UInputAction* GroupAction = Input->SelectGroupActions[Group])
		{
			EIC->BindAction(GroupAction, ETriggerEvent::Started, this, &ADTPlayerCharacter::HandleSelectGroup, Group);
		}
	}
}

void ADTPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	const bool bDead = Health && Health->IsDead();
	if (bStunned || bDead || !GetController())
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Casting)
	{
		// Rule: moving cancels a cast that is not castable while moving.
		Casting->SetMovementInputActive(!Axis.IsNearlyZero());
	}
	ApplyMoveInput(Axis);
}

void ADTPlayerCharacter::ApplyMoveInput(const FVector2D& Axis)
{
	if (!GetController())
	{
		return;
	}
	const FRotator YawRotation(0.f, GetController()->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Axis.X);
}

void ADTPlayerCharacter::HandleMoveReleased(const FInputActionValue& Value)
{
	if (Casting)
	{
		Casting->SetMovementInputActive(false);
	}
}

void ADTPlayerCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = UDTGameUserSettings::ScaleLookInput(Value.Get<FVector2D>());
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ADTPlayerCharacter::HandleJumpPressed(const FInputActionValue& Value)
{
	const bool bDead = Health && Health->IsDead();
	if (bStunned || bDead)
	{
		return;
	}
	if (Casting)
	{
		// Rule: jumping cancels a cast that is not castable while moving.
		Casting->NotifyJumped();
	}
	Jump();
}

void ADTPlayerCharacter::HandleJumpReleased(const FInputActionValue& Value)
{
	StopJumping();
}

void ADTPlayerCharacter::HandleZoom(const FInputActionValue& Value)
{
	if (CameraRig)
	{
		CameraRig->AddZoomInput(Value.Get<float>());
	}
}

void ADTPlayerCharacter::HandleToggleAimMode(const FInputActionValue& Value)
{
	if (Aiming)
	{
		Aiming->CycleResolver();
	}
}

void ADTPlayerCharacter::HandleToggleArmyScreen(const FInputActionValue& Value)
{
	if (ADTPlayerController* DTController = GetController<ADTPlayerController>())
	{
		DTController->ToggleArmyScreen();
	}
}

void ADTPlayerCharacter::HandleToggleArmyPanel(const FInputActionValue& Value)
{
	if (ADTPlayerController* DTController = GetController<ADTPlayerController>())
	{
		DTController->ToggleArmyPanel();
	}
}

void ADTPlayerCharacter::HandleToggleCursor(const FInputActionValue& Value)
{
	// The right click shows the cursor (designer, 2026-11-08), except while the Reap key waits for its mouse choice:
	// then it is the choice's right click (canon: eat the corpse for health).
	if (ChoiceSpell)
	{
		ConfirmAlternateChoice();
		return;
	}
	if (ADTPlayerController* DTController = GetController<ADTPlayerController>())
	{
		DTController->ToggleCursorMode();
	}
}

void ADTPlayerCharacter::HandleSlot(const FInputActionValue& Value, int32 SlotIndex)
{
	// A group selected: the bar is the order bar. Its order keys give the order, the other keys do nothing.
	if (Army && Army->GetSelectedGroup() != INDEX_NONE)
	{
		FDTOrderSlot OrderSlot;
		if (GetOrderInSlot(SlotIndex, OrderSlot))
		{
			GiveOrder(OrderSlot.Order);
		}
		return;
	}
	CastSlot(SlotIndex);
}

bool ADTPlayerCharacter::GetOrderInSlot(int32 SlotIndex, FDTOrderSlot& OutSlot) const
{
	for (const FDTOrderSlot& OrderSlot : OrderSlots)
	{
		if (OrderSlot.SlotIndex == SlotIndex && OrderSlot.Order != EArmyOrder::None)
		{
			OutSlot = OrderSlot;
			return true;
		}
	}
	return false;
}

bool ADTPlayerCharacter::GiveOrder(EArmyOrder Order)
{
	const int32 Group = Army ? Army->GetSelectedGroup() : INDEX_NONE;
	if (Group == INDEX_NONE || Order == EArmyOrder::None)
	{
		return false;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Group"), FText::AsNumber(Group + 1));
	const int32 NumSoldiers = Army->GetGroupMembers(Group).Num();
	Args.Add(TEXT("Count"), FText::AsNumber(NumSoldiers));
	if (NumSoldiers == 0)
	{
		OnPlayerMessage.Broadcast(FText::Format(EmptyGroupFormat, Args), /*bError*/ true);
		return false;
	}

	AActor* OrderTarget = nullptr;
	FVector OrderPlace = GetActorLocation();
	FText Format;
	switch (Order)
	{
	case EArmyOrder::Attack:
		OrderTarget = UDTCombatLibrary::FindAimedEnemy(this, OrderAimRange, OrderAimAngle, OrderAimRadius);
		if (!OrderTarget)
		{
			// Refused: the order bar stays open so the player can aim and try again.
			OnPlayerMessage.Broadcast(NoEnemyAimedText, /*bError*/ true);
			return false;
		}
		Format = AttackOrderFormat;
		break;
	case EArmyOrder::Move:
	{
		bool bInRange = true;
		OrderPlace = ComputeOrderPlace(bInRange);
		Format = MoveOrderFormat;
		break;
	}
	case EArmyOrder::Protect:
	default:
		Format = ProtectOrderFormat;
		break;
	}
	const int32 Reached = Army->IssueGroupOrder(Group, Order, OrderTarget, OrderPlace);
	Args.Add(TEXT("Count"), FText::AsNumber(Reached));
	if (OrderMarkers)
	{
		OrderMarkers->ShowOrder(Group, Order, OrderTarget, OrderPlace);
	}
	// An order swaps back to the spells at once (canon).
	Army->SelectGroup(INDEX_NONE);
	if (!Format.IsEmpty())
	{
		OnPlayerMessage.Broadcast(FText::Format(Format, Args), /*bError*/ false);
	}
	return true;
}

void ADTPlayerCharacter::HandleSelectGroup(const FInputActionValue& Value, int32 Group)
{
	SelectCommandGroup(Group);
}

int32 ADTPlayerCharacter::SelectCommandGroup(int32 Group)
{
	if (!Army)
	{
		return INDEX_NONE;
	}
	// A spell waiting for its placement or its mouse choice is dropped: the keys now give orders.
	CancelPlacement();
	const int32 Selected = Army->SelectGroup(Group);
	// The HUD flips the action bar to the order bar (OnGroupSelected); the messages are optional.
	FFormatNamedArguments Args;
	Args.Add(TEXT("Group"), FText::AsNumber(Group + 1));
	Args.Add(TEXT("Count"), FText::AsNumber(Army->GetGroupMembers(Group).Num()));
	const FText Message = Selected == INDEX_NONE ? FText::Format(GroupUnselectedFormat, Args) : FText::Format(GroupSelectedFormat, Args);
	if (!Message.IsEmpty())
	{
		OnPlayerMessage.Broadcast(Message, /*bError*/ false);
	}
	return Selected;
}

void ADTPlayerCharacter::CastSlot(int32 SlotIndex)
{
	if (!Casting || !ActionBar)
	{
		return;
	}
	USpellDefinition* Spell = ActionBar->GetSpellInSlot(SlotIndex);
	if (!Spell)
	{
		return; // Empty slot.
	}
	// Any spell key leaves the placement or the mouse choice in progress; the same key again only cancels it.
	const bool bWasPendingThis = PlacingSpell == Spell || ChoiceSpell == Spell;
	CancelPlacement();
	CancelChoice();
	if (bWasPendingThis)
	{
		return;
	}
	const UDTSpellEffect* Effect = Cast<UDTSpellEffect>(Spell->Effect);
	if (Effect && Effect->bPlacedWithClick)
	{
		BeginPlacement(Spell);
		return;
	}
	// The Reap key asks for a left or right click (canon).
	if (Cast<UDTSpellEffect_ReapChoice>(Effect))
	{
		BeginChoice(Spell);
		return;
	}
	// Raise: on the corpse under the crosshair.
	if (Cast<UDTSpellEffect_Corpse>(Effect))
	{
		CastOnAimedCorpse(Spell);
		return;
	}
	// Swap, Hunger: on the soldier under the crosshair.
	if (Cast<UDTSpellEffect_OnSoldier>(Effect))
	{
		CastOnAimedSoldier(Spell);
		return;
	}
	// Rot: refused, with a message, when no enemy is under the crosshair (it would only spend the global cooldown).
	if (const UDTSpellEffect_Rot* Rot = Cast<UDTSpellEffect_Rot>(Effect))
	{
		if (!Rot->FindTarget(this))
		{
			RefuseSpell(Spell, DTGameplayTags::Fail_NoTarget, Rot->NoTargetText);
			return;
		}
	}
	// Frenzy: refused, with a message, when no soldier stands to hear the shout.
	if (const UDTSpellEffect_Frenzy* Frenzy = Cast<UDTSpellEffect_Frenzy>(Effect))
	{
		if (Frenzy->FindSoldiers(this).Num() == 0)
		{
			RefuseSpell(Spell, DTGameplayTags::Fail_NoSoldier, Frenzy->NoSoldierText);
			return;
		}
	}
	FGameplayTag FailReason;
	Casting->TryCast(Spell, FailReason);
}

void ADTPlayerCharacter::BeginPlacement(USpellDefinition* Spell)
{
	const bool bDead = Health && Health->IsDead();
	if (bStunned || bDead || !Casting || !Spell)
	{
		return;
	}
	if (Casting->GetCooldownRemaining(Spell) > 0.f)
	{
		Casting->OnCastFailed.Broadcast(Spell, CastingTags::Fail_Cooldown);
		return;
	}
	PlacingSpell = Spell;
	UpdateCastZone();
}

void ADTPlayerCharacter::CancelPlacement()
{
	if (PlacingSpell)
	{
		PlacingSpell = nullptr;
		UpdateCastZone();
	}
}

void ADTPlayerCharacter::ConfirmPlacement()
{
	// The left click also answers a mouse choice (Reap: +5 Spirit).
	if (ChoiceSpell)
	{
		ConfirmChoice(/*bAlternate*/ false);
		return;
	}
	if (!PlacingSpell || !Casting)
	{
		return;
	}
	FGameplayTag FailReason;
	if (Casting->TryCast(PlacingSpell, FailReason) != ECastAttemptResult::Failed)
	{
		CancelPlacement();
	}
}

void ADTPlayerCharacter::HandleConfirmPlacement(const FInputActionValue& Value)
{
	ConfirmPlacement();
}

bool ADTPlayerCharacter::GetActionKeyBinding(const UInputAction* Action, FKey& OutKey, bool& bOutWithShift) const
{
	OutKey = EKeys::Invalid;
	bOutWithShift = false;
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!Action || !PC)
	{
		return false;
	}
	const UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!Subsystem)
	{
		return false;
	}
	const TArray<FKey> Keys = Subsystem->QueryKeysMappedToAction(Action);
	if (Keys.Num() == 0)
	{
		return false;
	}
	OutKey = Keys[0];
	bOutWithShift = ShiftChordedActions.Contains(const_cast<UInputAction*>(Action));
	return true;
}

// --- Damage, stun, death ---

void ADTPlayerCharacter::HandleDamaged(int32 Amount, AActor* DamageInstigator)
{
	if (Casting)
	{
		// Rule: each hit taken pushes the current cast back (never interrupts).
		Casting->NotifyHit();
	}
	const bool bDead = Health && Health->IsDead();
	ULayeredCharacterAnimInstance* Anim = GetBodyAnim();
	if (Anim && !bDead && !bStunned)
	{
		// Upper body only, in place: a hit never moves the character (canon). Unknown source = from the front.
		const bool bKnownSource = DamageInstigator && DamageInstigator != this;
		FVector HitFrom = bKnownSource ? DamageInstigator->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
		if (!DebugHitFromDirection.IsNearlyZero())
		{
			HitFrom = DebugHitFromDirection;
		}
		Anim->PlayHitReact(HitFrom);
	}
}

void ADTPlayerCharacter::ApplyStun(float Duration)
{
	const bool bDead = Health && Health->IsDead();
	if (Duration <= 0.f || bDead)
	{
		return;
	}
	bStunned = true;
	CancelPlacement();
	CancelChoice();
	if (Casting)
	{
		// Rule: a stun cancels the cast in progress, no other penalty than its duration.
		Casting->InterruptCast(CastingTags::End_Interrupted_Stun);
		Casting->SetCastingBlocked(true);
		Casting->SetMovementInputActive(false);
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
	}
	if (ULayeredCharacterAnimInstance* Anim = GetBodyAnim())
	{
		Anim->PlayStun();
	}
	GetWorldTimerManager().SetTimer(StunTimer, this, &ADTPlayerCharacter::EndStun, Duration, false);
	UE_LOG(LogDTPlayer, Log, TEXT("Player stunned for %.2f s."), Duration);
	OnStunStarted.Broadcast(Duration);
}

void ADTPlayerCharacter::EndStun()
{
	bStunned = false;
	if (ULayeredCharacterAnimInstance* Anim = GetBodyAnim())
	{
		Anim->StopStun();
	}
	const bool bDead = Health && Health->IsDead();
	if (Casting && !bDead)
	{
		Casting->SetCastingBlocked(false);
	}
	OnStunEnded.Broadcast();
}

void ADTPlayerCharacter::HandleDeath(AActor* Killer)
{
	const float RespawnDelay = (PlayerConfig && PlayerConfig->Combat) ? PlayerConfig->Combat->PlayerRespawnDelay : 0.f;
	UE_LOG(LogDTPlayer, Log, TEXT("Player died (killed by %s), respawn at the start in %.1f s (no run end yet)."), *GetNameSafe(Killer), RespawnDelay);
	if (RespawnDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &ADTPlayerCharacter::RespawnAtStart, RespawnDelay, false);
	}
	CancelPlacement();
	CancelChoice();
	if (Casting)
	{
		Casting->InterruptCast(CastingTags::End_Interrupted);
		Casting->SetCastingBlocked(true);
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->DisableMovement();
	}
}

void ADTPlayerCharacter::DebugHit(int32 Count)
{
	const float Damage = PlayerConfig ? PlayerConfig->DebugHitDamage : 0.f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UGameplayStatics::ApplyDamage(this, Damage, nullptr, nullptr, UDamageType::StaticClass());
	}
}

void ADTPlayerCharacter::DebugHitFrom(float Angle)
{
	DebugHitFromDirection = FRotator(0.f, GetActorRotation().Yaw + Angle, 0.f).Vector();
	DebugHit(1);
	DebugHitFromDirection = FVector::ZeroVector;
}

float ADTPlayerCharacter::GetBodyWorldYaw() const
{
	const USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || MeshComp->GetNumBones() == 0)
	{
		return static_cast<float>(GetActorRotation().Yaw);
	}
	// Root bone in world space, minus the mesh's authored yaw offset relative to the capsule (Manny: -90).
	const FQuat RootWorld = MeshComp->GetBoneTransform(0).GetRotation();
	return FRotator::NormalizeAxis(static_cast<float>(RootWorld.Rotator().Yaw - MeshComp->GetRelativeRotation().Yaw));
}

void ADTPlayerCharacter::DebugSimMove(FVector2D Axis, float Seconds)
{
	DebugSimAxis = Axis;
	DebugSimMoveTimeLeft = FMath::Max(0.f, Seconds);
	DebugTraceTimeLeft = DebugSimMoveTimeLeft + 1.f; // Keeps logging 1 s after the keys are released.
	DebugTraceElapsed = 0.f;
	DebugTraceNextLog = 0.f;
	UE_LOG(LogDTPlayer, Log, TEXT("DTSimMove: input (%.2f, %.2f) for %.2f s."), Axis.X, Axis.Y, Seconds);
}

void ADTPlayerCharacter::DebugSimJump()
{
	DebugTraceTimeLeft = 2.f;
	DebugTraceElapsed = 0.f;
	DebugTraceNextLog = 0.f;
	HandleJumpPressed(FInputActionValue(true));
	UE_LOG(LogDTPlayer, Log, TEXT("DTSimJump."));
}

void ADTPlayerCharacter::DebugSimLook(float Degrees)
{
	if (AController* PC = GetController())
	{
		FRotator Control = PC->GetControlRotation();
		Control.Yaw = FRotator::NormalizeAxis(static_cast<float>(Control.Yaw) + Degrees);
		PC->SetControlRotation(Control);
	}
}

void ADTPlayerCharacter::TickDebugSim(float DeltaSeconds)
{
#if !UE_BUILD_SHIPPING
	if (ADTPlayerCharacter* Defaults = GetMutableDefault<ADTPlayerCharacter>(); Defaults && !Defaults->DebugPendingConsoleCommand.IsEmpty())
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (PC && PC->IsLocalController())
		{
			const FString Command = Defaults->DebugPendingConsoleCommand;
			Defaults->DebugPendingConsoleCommand.Reset();
			UE_LOG(LogDTPlayer, Log, TEXT("Debug bridge: running '%s'."), *Command);
			PC->ConsoleCommand(Command, true);
		}
	}
#endif

	if (DebugSimMoveTimeLeft > 0.f)
	{
		const bool bDead = Health && Health->IsDead();
		if (!bStunned && !bDead)
		{
			if (Casting)
			{
				Casting->SetMovementInputActive(true);
			}
			ApplyMoveInput(DebugSimAxis);
		}
		DebugSimMoveTimeLeft -= DeltaSeconds;
		if (DebugSimMoveTimeLeft <= 0.f)
		{
			DebugSimMoveTimeLeft = 0.f;
			if (Casting)
			{
				Casting->SetMovementInputActive(false);
			}
			UE_LOG(LogDTPlayer, Log, TEXT("DTSimMove: released."));
		}
	}
	if (DebugTraceTimeLeft <= 0.f)
	{
		return;
	}
	DebugTraceTimeLeft -= DeltaSeconds;
	DebugTraceElapsed += DeltaSeconds;
	if (DebugTraceElapsed + KINDA_SMALL_NUMBER < DebugTraceNextLog)
	{
		return;
	}
	DebugTraceNextLog += 0.1f;
	const ULayeredCharacterAnimInstance* Anim = GetBodyAnim();
	const UAnimSequence* Clip = Anim ? Anim->GetCurrentLocomotionClip() : nullptr;
	const AController* PC = GetController();
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	UE_LOG(LogDTPlayer, Log, TEXT("DTSim t=%.2f speed=%.0f falling=%d actorYaw=%.1f bodyYaw=%.1f aimYaw=%.1f bodyOffset=%.1f state=%d clip=%s clipTime=%.2f"),
		DebugTraceElapsed, GetVelocity().Size2D(), Move && Move->IsFalling() ? 1 : 0,
		GetActorRotation().Yaw, GetBodyWorldYaw(), PC ? PC->GetControlRotation().Yaw : 0.f,
		Anim ? Anim->GetBodyYawOffset() : 0.f, Anim ? static_cast<int32>(Anim->GetLocomotionState()) : -1,
		Clip ? *Clip->GetName() : TEXT("<none>"), Anim ? Anim->GetLocomotionClipTime(Clip) : 0.f);
}

void ADTPlayerCharacter::RespawnAtStart()
{
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* PC = GetController())
	{
		PC->SetControlRotation(StartTransform.Rotator());
	}
	DebugRevive();
	if (Combat)
	{
		Combat->ResetCombat();
	}
}

FGenericTeamId ADTPlayerCharacter::GetGenericTeamId() const
{
	return FGenericTeamId(0); // The player's side (soldiers will join it).
}

void ADTPlayerCharacter::DebugRevive()
{
	if (Health)
	{
		Health->Revive();
	}
	if (Casting)
	{
		Casting->SetCastingBlocked(bStunned);
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
	}
}

void ADTPlayerCharacter::DebugFillSouls()
{
	if (Souls)
	{
		Souls->SetValue(Souls->GetMaxValue());
		UE_LOG(LogDTPlayer, Log, TEXT("Souls: %d / %d"), Souls->GetValue(), Souls->GetMaxValue());
	}
}

ADTEnemyCharacter* ADTPlayerCharacter::DebugSummonSoldier(EDTRank Rank)
{
	UWorld* World = GetWorld();
	UClass* SoldierClass = PlayerConfig ? PlayerConfig->DebugSoldierClass.LoadSynchronous() : nullptr;
	if (!World || !Army || !SoldierClass)
	{
		UE_LOG(LogDTPlayer, Warning, TEXT("DebugSummonSoldier: no world, army or DebugSoldierClass (PlayerConfig)."));
		return nullptr;
	}
	if (Army->IsFull())
	{
		UE_LOG(LogDTPlayer, Log, TEXT("DebugSummonSoldier: the army is full (%d / %d)."), Army->GetNumMembers(), Army->MaxMembers);
		return nullptr;
	}
	// At the player's side, a little more each time so the soldiers do not stand in one another.
	const float Distance = PlayerConfig->DebugSoldierDistance;
	const float Side = (Army->GetNumMembers() % 2 == 0) ? 1.f : -1.f;
	const FVector Offset = GetActorRightVector() * Side * Distance + GetActorForwardVector() * (Army->GetNumMembers() / 2) * -0.5f * Distance;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ADTEnemyCharacter* Soldier = World->SpawnActor<ADTEnemyCharacter>(SoldierClass, GetActorLocation() + Offset, GetActorRotation(), Params);
	if (!Soldier)
	{
		UE_LOG(LogDTPlayer, Warning, TEXT("DebugSummonSoldier: could not spawn %s."), *GetNameSafe(SoldierClass));
		return nullptr;
	}
	Soldier->SetRank(Rank);
	// The raise needs a corpse: it dies, then rises at once for the player (no Spirit paid).
	UHealthComponent* SoldierHealth = Soldier->GetHealth();
	if (SoldierHealth)
	{
		UGameplayStatics::ApplyDamage(Soldier, static_cast<float>(SoldierHealth->GetHealth()) + 1.f, nullptr, nullptr, UDamageType::StaticClass());
	}
	if (!SoldierHealth || !SoldierHealth->IsDead() || !Army->AddMember(Soldier))
	{
		UE_LOG(LogDTPlayer, Warning, TEXT("DebugSummonSoldier: %s could not join the army."), *GetNameSafe(Soldier));
		Soldier->Destroy();
		return nullptr;
	}
	Soldier->BeginRaise(this, 0.f, 0.f);
	UE_LOG(LogDTPlayer, Log, TEXT("DebugSummonSoldier: %s (%s) joins the army (%d / %d)."), *Soldier->GetName(),
		*UEnum::GetValueAsString(Rank), Army->GetNumMembers(), Army->MaxMembers);
	return Soldier;
}

int32 ADTPlayerCharacter::DebugKillEnemies(float Radius)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}
	int32 Killed = 0;
	for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
	{
		ADTEnemyCharacter* Enemy = *It;
		UHealthComponent* EnemyHealth = Enemy ? Enemy->GetHealth() : nullptr;
		if (!EnemyHealth || EnemyHealth->IsDead() || Enemy->IsSoldier()
			|| (Radius > 0.f && FVector::Dist(Enemy->GetActorLocation(), GetActorLocation()) > Radius))
		{
			continue;
		}
		UGameplayStatics::ApplyDamage(Enemy, static_cast<float>(EnemyHealth->GetHealth()), GetController(), this, UDamageType::StaticClass());
		++Killed;
	}
	UE_LOG(LogDTPlayer, Log, TEXT("DebugKillEnemies: %d killed."), Killed);
	return Killed;
}

int32 ADTPlayerCharacter::DebugResetEnemies(bool bAlsoSoldiers)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}
	int32 Count = 0;
	for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
	{
		if (It->IsSoldier() && !bAlsoSoldiers)
		{
			continue; // The player's soldiers stay.
		}
		It->ResetEnemy();
		++Count;
	}
	UE_LOG(LogDTPlayer, Log, TEXT("DebugResetEnemies: %d reset."), Count);
	return Count;
}

void ADTPlayerCharacter::DebugResetCooldowns()
{
	if (Casting)
	{
		Casting->ResetCooldowns();
		UE_LOG(LogDTPlayer, Log, TEXT("DebugResetCooldowns: every spell is ready."));
	}
}

void ADTPlayerCharacter::SetEquippedVariants(const TArray<FName>& VariantIds)
{
	EquippedVariants = VariantIds;
	// Lasting rules (Heavy Splinters' single charge, Long Power's cooldown): each spell's effect sets or clears its own.
	const UActionBarLayout* Layout = PlayerConfig ? PlayerConfig->ActionBar.Get() : nullptr;
	if (!Layout || !Casting)
	{
		return;
	}
	for (USpellDefinition* Spell : Layout->Slots)
	{
		if (const UDTSpellEffect* Effect = Spell ? Cast<UDTSpellEffect>(Spell->Effect) : nullptr)
		{
			Effect->ApplyVariantRules(this, Casting, Spell);
		}
	}
	UE_LOG(LogDTPlayer, Log, TEXT("%s: %d spell variant(s) equipped: %s"), *GetName(), EquippedVariants.Num(),
		*FString::JoinBy(EquippedVariants, TEXT(", "), [](const FName& Id) { return Id.ToString(); }));
}
