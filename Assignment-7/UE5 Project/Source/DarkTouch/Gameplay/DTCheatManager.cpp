#include "DTCheatManager.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "DTPauseMenuWidget.h"
#include "DTPlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyAIController.h"
#include "ArmyComponent.h"
#include "CastingComponent.h"
#include "HealthComponent.h"
#include "SpellDefinition.h"
#include "DTPlayerCombatComponent.h"
#include "EngineUtils.h"
#include "ResourcePoolComponent.h"
#include "AimingComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "DTClothGaps.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "LayeredCharacterAnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "AnimationRuntime.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTCheat, Log, All);

ADTPlayerCharacter* UDTCheatManager::GetPlayerCharacter() const
{
	const APlayerController* PC = GetPlayerController();
	return PC ? Cast<ADTPlayerCharacter>(PC->GetPawn()) : nullptr;
}

void UDTCheatManager::DTToggleCursor()
{
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetPlayerController()))
	{
		Controller->ToggleCursorMode();
		UE_LOG(LogDTCheat, Log, TEXT("Cursor mode %d, cursor shown %d, camera locked %d."), Controller->IsCursorModeActive(), Controller->ShouldShowMouseCursor(), Controller->IsLookInputIgnored());
	}
}

void UDTCheatManager::DTPauseMenu(int32 Page)
{
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetPlayerController()))
	{
		Controller->OpenPauseMenu();
		if (UDTPauseMenuWidget* Menu = Controller->GetPauseMenu(); Menu && Page == 1)
		{
			Menu->ShowSettingsPage();
		}
		else if (Menu && Page == 2)
		{
			Menu->ShowDebugPage();
		}
		UE_LOG(LogDTCheat, Log, TEXT("Pause menu open %d, world paused %d."), Controller->IsPauseMenuOpen(), Controller->IsPaused());
	}
}

void UDTCheatManager::DTPressPauseKey()
{
	ADTPlayerController* Controller = Cast<ADTPlayerController>(GetPlayerController());
	if (Controller && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		const FKeyEvent KeyEvent(Controller->PauseKey, FModifierKeysState(), 0, false, 0, 0);
		const bool bUsed = FSlateApplication::Get().ProcessKeyDownEvent(KeyEvent);
		UE_LOG(LogDTCheat, Log, TEXT("Pause key used %d, menu open %d, world paused %d."), bUsed, Controller->IsPauseMenuOpen(), Controller->IsPaused());
	}
}

void UDTCheatManager::DTHitPlayer(int32 Count)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugHit(FMath::Max(1, Count));
	}
}

void UDTCheatManager::DTHitPlayerFrom(float Angle)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugHitFrom(Angle);
	}
}

void UDTCheatManager::DTStunPlayer(float Duration)
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	if (!Player)
	{
		return;
	}
	if (Duration <= 0.f)
	{
		Duration = Player->PlayerConfig ? Player->PlayerConfig->DebugStunDuration : 0.f;
	}
	Player->ApplyStun(Duration);
}

void UDTCheatManager::DTAimMode()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		if (UAimingComponent* Aiming = Player->GetAiming())
		{
			Aiming->CycleResolver();
		}
	}
}

void UDTCheatManager::DTRevivePlayer()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugRevive();
	}
}

void UDTCheatManager::DTSouls(int32 Count)
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	if (UResourcePoolComponent* Souls = Player ? Player->GetSouls() : nullptr)
	{
		Souls->SetValue(Count);
		UE_LOG(LogDTCheat, Log, TEXT("Souls set to %d/%d."), Souls->GetValue(), Souls->GetMaxValue());
	}
}

void UDTCheatManager::DTProcSplinters()
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	if (UDTPlayerCombatComponent* Combat = Player ? Player->GetCombat() : nullptr)
	{
		Combat->DebugForceSplintersProc();
		UE_LOG(LogDTCheat, Log, TEXT("Splinters proc forced: %d empowered."), Combat->GetEmpoweredSplinters());
	}
}

void UDTCheatManager::DTResetEnemies(bool bAlsoSoldiers)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugResetEnemies(bAlsoSoldiers);
	}
}

void UDTCheatManager::DTCombatReport()
{
	UWorld* World = GetWorld();
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	if (!World || !Player)
	{
		return;
	}
	const UHealthComponent* PlayerHealth = Player->GetHealth();
	const UResourcePoolComponent* Souls = Player->GetSouls();
	const UDTPlayerCombatComponent* Combat = Player->GetCombat();
	const UCastingComponent* Casting = Player->GetCasting();
	const USpellDefinition* Splinters = Combat ? Combat->GetSplintersSpell() : nullptr;
	UE_LOG(LogDTCheat, Log, TEXT("Combat report: player HP %d/%d, Souls %d/%d, Splinters charges %d, empowered %d, free spender %s, casting %s."),
		PlayerHealth ? PlayerHealth->GetHealth() : -1, PlayerHealth ? PlayerHealth->GetMaxHealth() : -1,
		Souls ? Souls->GetValue() : -1, Souls ? Souls->GetMaxValue() : -1,
		(Casting && Splinters) ? Casting->GetCharges(Splinters) : -1,
		Combat ? Combat->GetEmpoweredSplinters() : -1,
		(Combat && Combat->HasFreeSpender()) ? TEXT("yes") : TEXT("no"),
		(Casting && Casting->GetCurrentSpell()) ? *Casting->GetCurrentSpell()->GetName() : TEXT("nothing"));
	for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
	{
		const ADTEnemyCharacter* Enemy = *It;
		const UHealthComponent* Health = Enemy->GetHealth();
		const ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(Enemy->GetController());
		UE_LOG(LogDTCheat, Log, TEXT("  %s: %s, HP %d/%d, %.0f cm from the player%s."),
			*Enemy->GetActorNameOrLabel(),
			AI ? *UEnum::GetDisplayValueAsText(AI->GetState()).ToString() : TEXT("no AI"),
			Health ? Health->GetHealth() : -1, Health ? Health->GetMaxHealth() : -1,
			FVector::Dist(Enemy->GetActorLocation(), Player->GetActorLocation()),
			Enemy->IsAttacking() ? TEXT(", swinging") : TEXT(""));
	}
}

void UDTCheatManager::DTCastSlot(int32 Slot)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->CastSlot(Slot - 1);
	}
}

void UDTCheatManager::DTConfirmPlacement()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->ConfirmPlacement();
	}
}

void UDTCheatManager::DTRebind(FName MappingName, FName KeyName)
{
	const APlayerController* PC = GetPlayerController();
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	UEnhancedInputUserSettings* UserSettings = Subsystem ? Subsystem->GetUserSettings() : nullptr;
	const FKey NewKey(KeyName);
	if (!UserSettings || !NewKey.IsValid())
	{
		UE_LOG(LogDTCheat, Warning, TEXT("DTRebind: needs Enhanced Input user settings enabled and a valid key name (got '%s')."), *KeyName.ToString());
		return;
	}
	FMapPlayerKeyArgs Args;
	Args.MappingName = MappingName;
	Args.Slot = EPlayerMappableKeySlot::First;
	Args.NewKey = NewKey;
	if (const FPlayerKeyMapping* Existing = UserSettings->FindCurrentMappingForSlot(MappingName, EPlayerMappableKeySlot::First))
	{
		// Same device as the default mapping, so the existing slot is changed instead of a new one being added.
		Args.HardwareDeviceId = Existing->GetHardwareDeviceId().HardwareDeviceIdentifier;
	}
	FGameplayTagContainer FailureReason;
	UserSettings->MapPlayerKey(Args, FailureReason);
	if (!FailureReason.IsEmpty())
	{
		UE_LOG(LogDTCheat, Warning, TEXT("DTRebind %s -> %s failed: %s"), *MappingName.ToString(), *KeyName.ToString(), *FailureReason.ToStringSimple());
		return;
	}
	UserSettings->ApplySettings();
	UserSettings->AsyncSaveSettings();
	UE_LOG(LogDTCheat, Log, TEXT("DTRebind: %s is now on %s."), *MappingName.ToString(), *KeyName.ToString());
}

void UDTCheatManager::DTSimMove(float X, float Y, float Seconds)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugSimMove(FVector2D(X, Y), Seconds);
	}
}

void UDTCheatManager::DTSimJump()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugSimJump();
	}
}

void UDTCheatManager::DTSimLook(float Degrees)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugSimLook(Degrees);
	}
}

void UDTCheatManager::DTSimPitch(float Degrees)
{
	if (APlayerController* PC = GetPlayerController())
	{
		FRotator Control = PC->GetControlRotation();
		Control.Pitch = FRotator::NormalizeAxis(static_cast<float>(Control.Pitch) + Degrees);
		PC->SetControlRotation(Control);
	}
}

namespace DTCheatGuards
{
	/** Distance of a bone from its reference pose, in component space (0 = the mesh is not posed). */
	float OffRefPose(const USkeletalMeshComponent* Mesh, FName Bone)
	{
		const int32 Index = Mesh && Mesh->GetSkeletalMeshAsset() ? Mesh->GetBoneIndex(Bone) : INDEX_NONE;
		if (Index == INDEX_NONE)
		{
			return -1.f;
		}
		const FVector Posed = Mesh->GetBoneTransform(Index, FTransform::Identity).GetLocation();
		const FVector Ref = FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh->GetSkeletalMeshAsset()->GetRefSkeleton(), Index).GetLocation();
		return static_cast<float>(FVector::Dist(Posed, Ref));
	}

	FString Describe(const USkeletalMeshComponent* Mesh)
	{
		if (!Mesh)
		{
			return TEXT("none");
		}
		const UAnimInstance* Anim = Mesh->GetAnimInstance();
		return FString::Printf(TEXT("%s mode %d anim %s visible %d tickopt %d hand_r off ref %.1f cm"),
			Mesh->GetSkeletalMeshAsset() ? *Mesh->GetSkeletalMeshAsset()->GetName() : TEXT("no mesh"),
			static_cast<int32>(Mesh->GetAnimationMode()), Anim ? *Anim->GetClass()->GetName() : TEXT("none"),
			Mesh->IsVisible() ? 1 : 0, static_cast<int32>(Mesh->VisibilityBasedAnimTickOption), OffRefPose(Mesh, TEXT("hand_r")));
	}
}

void UDTCheatManager::DTDebugGuards()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
	{
		const ADTEnemyCharacter* Enemy = *It;
		const USkeletalMeshComponent* Mesh = Enemy->GetMesh();
		const ULayeredCharacterAnimInstance* Layered = Mesh ? Cast<ULayeredCharacterAnimInstance>(Mesh->GetAnimInstance()) : nullptr;
		const UAnimSequence* Clip = Layered ? Layered->GetCurrentLocomotionClip() : nullptr;
		UE_LOG(LogDTCheat, Log, TEXT("DTDebugGuards %s speed %.0f clip %s | driver: %s | visual: %s"), *Enemy->GetName(),
			Enemy->GetVelocity().Size(), Clip ? *Clip->GetName() : TEXT("none"), *DTCheatGuards::Describe(Mesh),
			*DTCheatGuards::Describe(Enemy->GetVisualMesh()));
	}
}

void UDTCheatManager::DTKillEnemies(float Radius)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugKillEnemies(Radius);
	}
}

void UDTCheatManager::DTSummonSoldier(int32 Rank)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugSummonSoldier(static_cast<EDTRank>(FMath::Clamp(Rank, 0, static_cast<int32>(EDTRank::General))));
	}
}

void UDTCheatManager::DTResetCooldowns()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugResetCooldowns();
	}
}

void UDTCheatManager::DTGroupAll(int32 Group)
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!Army)
	{
		return;
	}
	int32 Count = 0;
	for (AActor* Member : Army->GetMembers())
	{
		Count += Army->SetInGroup(Member, Group - 1, true) ? 1 : 0;
	}
	UE_LOG(LogDTCheat, Log, TEXT("DTGroupAll: %d soldiers in group %d."), Count, Group);
}

void UDTCheatManager::DTSelectGroup(int32 Group)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		UE_LOG(LogDTCheat, Log, TEXT("DTSelectGroup: selected %d."), Player->SelectCommandGroup(Group - 1) + 1);
	}
}

void UDTCheatManager::DTOrder(int32 Order)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		const EArmyOrder Wanted = Order == 1 ? EArmyOrder::Attack : (Order == 2 ? EArmyOrder::Protect : EArmyOrder::Move);
		UE_LOG(LogDTCheat, Log, TEXT("DTOrder %d: given %d."), Order, Player->GiveOrder(Wanted));
	}
}

void UDTCheatManager::DTGiveSpirit(int32 Amount)
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->DebugGiveSpirit(Amount);
	}
}

void UDTCheatManager::DTAlternateChoice()
{
	if (ADTPlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->ConfirmAlternateChoice();
	}
}

void UDTCheatManager::DTArmyReport()
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	const UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!Army)
	{
		return;
	}
	const UResourcePoolComponent* SpiritPool = Player->GetSpirit();
	UE_LOG(LogDTCheat, Log, TEXT("ARMY %d / %d soldiers, Spirit %d / %d"), Army->GetNumMembers(), Army->MaxMembers,
		SpiritPool ? SpiritPool->GetValue() : 0, SpiritPool ? SpiritPool->GetMaxValue() : 0);
	for (AActor* Member : Army->GetMembers())
	{
		const ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(Member);
		const UHealthComponent* SoldierHealth = Soldier ? Soldier->GetHealth() : nullptr;
		const ADTEnemyAIController* AI = Soldier ? Cast<ADTEnemyAIController>(Soldier->GetController()) : nullptr;
		UE_LOG(LogDTCheat, Log, TEXT("  %s rank %s %s HP %d/%d state %s target %s, %.0f cm from the player"),
			*GetNameSafe(Member), Soldier ? *UEnum::GetValueAsString(Soldier->Rank) : TEXT("?"),
			Soldier && Soldier->IsBeingRaised() ? TEXT("RISING") : (Soldier && Soldier->IsDead() ? TEXT("FALLEN") : TEXT("alive")),
			SoldierHealth ? SoldierHealth->GetHealth() : 0, SoldierHealth ? SoldierHealth->GetMaxHealth() : 0,
			AI ? *UEnum::GetValueAsString(AI->GetState()) : TEXT("-"), AI ? *GetNameSafe(AI->GetTarget()) : TEXT("-"),
			FVector::Dist(Member->GetActorLocation(), Player->GetActorLocation()));
	}
}

void UDTCheatManager::DTKillSoldiers()
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	const UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!Army)
	{
		return;
	}
	for (AActor* Member : Army->GetMembers())
	{
		const UHealthComponent* SoldierHealth = Member ? Member->FindComponentByClass<UHealthComponent>() : nullptr;
		if (SoldierHealth && !SoldierHealth->IsDead())
		{
			UGameplayStatics::ApplyDamage(Member, static_cast<float>(SoldierHealth->GetHealth()), nullptr, nullptr, UDamageType::StaticClass());
		}
	}
}

void UDTCheatManager::DTClothProbe(float Seconds)
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	USkeletalMeshComponent* Visual = Player ? Player->GetVisualMesh() : nullptr;
	UWorld* World = GetWorld();
	if (!Visual || !World)
	{
		UE_LOG(LogDTCheat, Warning, TEXT("DTClothProbe: no player visual mesh."));
		return;
	}
	ClothProbeMesh = Visual;
	ClothProbeMaxGap.Reset();
	ClothProbeGapSum.Reset();
	ClothProbeFrames = 0;
	ClothProbeEmptyFrames = 0;
	ClothProbeEndTime = World->GetTimeSeconds() + FMath::Max(0.5f, Seconds);
	Visual->bWaitForParallelClothTask = true; // GetCurrentClothingData_GameThread needs the finished task
	UE_LOG(LogDTCheat, Log, TEXT("DTClothProbe start: mesh %s, LOD %d, physics %d, active cloth assets %d, can simulate %d, disabled %d, suspended %d, instances %d, blend %.2f"),
		*GetNameSafe(Visual->GetSkeletalMeshAsset()), Visual->GetPredictedLODLevel(), World->bShouldSimulatePhysics,
		Visual->GetSkeletalMeshAsset() && Visual->GetSkeletalMeshAsset()->HasActiveClothingAssets(), Visual->CanSimulateClothing(),
		Visual->bDisableClothSimulation, Visual->IsClothingSimulationSuspended(), Visual->GetClothingSimulationInstances().Num(),
		Visual->ClothBlendWeight);
	World->GetTimerManager().SetTimer(ClothProbeTimer, this, &UDTCheatManager::TickClothProbe, 0.016f, true);
}

void UDTCheatManager::TickClothProbe()
{
	UWorld* World = GetWorld();
	if (!World || !ClothProbeMesh)
	{
		return;
	}
	TArray<float> Gaps, MaxDistances;
	if (DTClothGaps::Compute(*ClothProbeMesh, Gaps, MaxDistances))
	{
		ClothProbeMaxGap.SetNumZeroed(Gaps.Num());
		ClothProbeGapSum.SetNumZeroed(Gaps.Num());
		ClothProbeAllowed = MaxDistances;
		for (int32 V = 0; V < Gaps.Num(); ++V)
		{
			ClothProbeMaxGap[V] = FMath::Max(ClothProbeMaxGap[V], static_cast<double>(Gaps[V]));
			ClothProbeGapSum[V] += Gaps[V];
		}
	}
	else
	{
		++ClothProbeEmptyFrames;
	}
	++ClothProbeFrames;
	if (World->GetTimeSeconds() < ClothProbeEndTime)
	{
		return;
	}
	World->GetTimerManager().ClearTimer(ClothProbeTimer);
	// Pinned = max distance 0 in the mask, free = may move at least 5 cm.
	double PinnedMax = 0.0, FreeMax = 0.0, FreeMeanSum = 0.0;
	float MaskMax = 0.f;
	int32 Pinned = 0, Free = 0, FreeOver5 = 0;
	const int32 Frames = FMath::Max(1, ClothProbeFrames - ClothProbeEmptyFrames);
	for (int32 V = 0; V < ClothProbeMaxGap.Num() && V < ClothProbeAllowed.Num(); ++V)
	{
		const float Allowed = ClothProbeAllowed[V];
		MaskMax = FMath::Max(MaskMax, Allowed);
		if (Allowed <= 0.01f)
		{
			++Pinned;
			PinnedMax = FMath::Max(PinnedMax, ClothProbeMaxGap[V]);
		}
		else if (Allowed >= 5.f)
		{
			++Free;
			FreeMax = FMath::Max(FreeMax, ClothProbeMaxGap[V]);
			FreeMeanSum += ClothProbeGapSum[V] / Frames;
			FreeOver5 += ClothProbeMaxGap[V] > 5.0 ? 1 : 0;
		}
	}
	UE_LOG(LogDTCheat, Log, TEXT("DTClothProbe end: %d samples (%d without cloth data), mask max %.1f cm, gap sim vs skinned (cm): pinned %d particles max %.1f | free %d particles mean %.1f max %.1f, %d went over 5 cm | LOD %d"),
		ClothProbeFrames, ClothProbeEmptyFrames, MaskMax, Pinned, PinnedMax, Free, Free ? FreeMeanSum / Free : 0.0, FreeMax, FreeOver5,
		ClothProbeMesh->GetPredictedLODLevel());
	ClothProbeMesh = nullptr;
}

void UDTCheatManager::DTVariant(FName VariantId)
{
	ADTPlayerCharacter* Player = GetPlayerCharacter();
	if (!Player)
	{
		UE_LOG(LogDTCheat, Warning, TEXT("DTVariant: no player."));
		return;
	}
	TArray<FName> Variants = Player->GetEquippedVariants();
	if (!VariantId.IsNone())
	{
		if (Variants.Remove(VariantId) == 0)
		{
			Variants.Add(VariantId);
		}
		Player->SetEquippedVariants(Variants);
	}
	UE_LOG(LogDTCheat, Log, TEXT("DTVariant: equipped for this run: %s"),
		*FString::JoinBy(Player->GetEquippedVariants(), TEXT(", "), [](const FName& Id) { return Id.ToString(); }));
}
