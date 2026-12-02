#include "DTEnemyCharacter.h"
#include "DTStatusComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "AIController.h"
#include "ArmyComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "DTCombatLibrary.h"
#include "StatGradesComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DTEnemyAIController.h"
#include "DTEnemyDefinition.h"
#include "DTProjectile.h"
#include "DTVisualMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OverheadBarComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTEnemy, Log, All);

ADTEnemyCharacter::ADTEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = ADTEnemyAIController::StaticClass();

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	OverheadBar = CreateDefaultSubobject<UOverheadBarComponent>(TEXT("OverheadBar"));
	OverheadBar->SetupAttachment(RootComponent);
	VisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(GetMesh());
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Grades = CreateDefaultSubobject<UStatGradesComponent>(TEXT("Grades"));
	CorpseInfo = CreateDefaultSubobject<UWidgetComponent>(TEXT("CorpseInfo"));
	CorpseInfo->SetupAttachment(RootComponent);
	CorpseInfo->SetWidgetSpace(EWidgetSpace::Screen);
	CorpseInfo->SetDrawAtDesiredSize(true);
	CorpseInfo->SetPivot(FVector2D(0.5f, 1.f));
	CorpseInfo->SetWidgetClass(UDTCorpseInfoWidget::StaticClass());
	CorpseInfo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CorpseInfo->SetVisibility(false);

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		// Faces its focus (the target) while it runs and while it swings.
		Move->bOrientRotationToMovement = false;
		Move->bUseControllerDesiredRotation = true;
	}
}

void ADTEnemyCharacter::OnConstruction(const FTransform& Transform)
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

void ADTEnemyCharacter::ApplyVisualMesh()
{
	if (VisualBodyMesh && !VisualRetargeter)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has a VisualBodyMesh but no VisualRetargeter: the body mesh is shown instead."), *GetName());
	}
	FDTVisualMesh::Apply(GetMesh(), VisualMesh, VisualBodyMesh, VisualRetargeter);
}

void ADTEnemyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	ApplyDefinition();
}

void ADTEnemyCharacter::ApplyDefinition()
{
	if (!Definition)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has no Definition: assign its DA_Enemy_* asset in the Blueprint."), *GetName());
		return;
	}
	if (Health)
	{
		Health->Config = Definition->Health;
	}
	if (OverheadBar)
	{
		OverheadBar->Config = Definition->OverheadBar;
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = Definition->MoveSpeed;
		Move->RotationRate = FRotator(0.f, Definition->TurnRate, 0.f);
	}
}

void ADTEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();
	RollIdentity();
	// Again at BeginPlay (as the player): a Guard placed in the level is copied into the play world without
	// OnConstruction, and its visible mesh then gets a fresh retarget anim instance with no retargeter (stuck in A-pose).
	ApplyVisualMesh();
	// The weapons follow the mesh the player sees (the AccuRIG body when there is one).
	USkeletalMeshComponent* Shown = VisualMesh && VisualMesh->GetSkeletalMeshAsset() && VisualMesh->IsVisible() ? VisualMesh.Get() : GetMesh();
	FDTVisualMesh::AttachHeldItems(this, Shown, HeldItems, HeldItemComponents);
	if (Health)
	{
		Health->OnDamaged.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleDamaged);
		Health->OnDeath.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleDeath);
		Health->OnHealthChanged.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleHealthChanged);
		if (OverheadBar)
		{
			OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
			OverheadBar->SetDead(Health->IsDead());
		}
	}
	RefreshRankSymbol();
	if (IdleBreakAnimations.Num() > 0)
	{
		NextIdleBreakDelay = PickIdleBreakDelay();
		GetWorldTimerManager().SetTimer(IdleBreakTimer, this, &ADTEnemyCharacter::TickIdleBreak, IdleBreakCheckInterval, true);
	}
}

void ADTEnemyCharacter::SetRank(EDTRank NewRank)
{
	Rank = NewRank;
	RefreshRankSymbol();
}

void ADTEnemyCharacter::RefreshRankSymbol()
{
	if (!OverheadBar)
	{
		return;
	}
	if (!RankStyle)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has no RankStyle: its health bar shows no rank symbol. Assign DA_RankStyle in the Blueprint."), *GetName());
		OverheadBar->SetBadge(EUIKitBadgeShape::None, FLinearColor::White);
		return;
	}
	OverheadBar->SetBadge(RankStyle->GetBarSymbol(Rank), RankStyle->GetRankTextColor(Rank));
}

void ADTEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ADTEnemyCharacter::IsDead() const
{
	return Health && Health->IsDead();
}

bool ADTEnemyCharacter::IsAimTargetable() const
{
	// The player's own soldiers are never a target of the aim assist.
	return !IsDead() && !IsHidden() && !IsSoldier() && !bBeingRaised;
}

FVector ADTEnemyCharacter::GetAimTargetPoint() const
{
	return GetActorLocation(); // Capsule centre (chest height).
}

FGenericTeamId ADTEnemyCharacter::GetGenericTeamId() const
{
	// A soldier fights on its commander's side.
	if (const IGenericTeamAgentInterface* CommanderTeam = Cast<const IGenericTeamAgentInterface>(Commander.Get()))
	{
		return CommanderTeam->GetGenericTeamId();
	}
	return FGenericTeamId(Definition ? Definition->TeamId : 1);
}

USkeletalMeshComponent* ADTEnemyCharacter::GetShownMesh() const
{
	return VisualMesh && VisualMesh->GetSkeletalMeshAsset() && VisualMesh->IsVisible() ? VisualMesh.Get() : GetMesh();
}

FVector ADTEnemyCharacter::GetCorpseLocation() const
{
	const USkeletalMeshComponent* Shown = GetShownMesh();
	static const FName Pelvis(TEXT("pelvis"));
	if (Shown && Shown->GetBoneIndex(Pelvis) != INDEX_NONE)
	{
		return Shown->GetBoneLocation(Pelvis);
	}
	return GetActorLocation();
}

void ADTEnemyCharacter::SetAimedAsCorpse(bool bAimed, const FText& CostLine)
{
	const bool bChanged = bAimedAsCorpse != bAimed;
	bAimedAsCorpse = bAimed;
	if (bChanged)
	{
		ApplyAuraGlow();
	}
	if (CorpseInfo)
	{
		if (bAimed)
		{
			// Canon: aiming at a corpse opens its widget above it.
			RefreshCorpseInfo(CostLine);
			const float Height = RankStyle ? RankStyle->CorpseInfoHeight : 90.f;
			CorpseInfo->SetWorldLocation(GetCorpseLocation() + FVector(0.f, 0.f, Height));
		}
		CorpseInfo->SetVisibility(bAimed);
	}
}

void ADTEnemyCharacter::RollIdentity()
{
	if (UnitName.IsEmpty() && Definition && Definition->Names)
	{
		const TArray<FName> Rows = Definition->Names->GetRowNames();
		if (Rows.Num() > 0)
		{
			if (const FDTMobNameRow* Row = Definition->Names->FindRow<FDTMobNameRow>(Rows[FMath::RandRange(0, Rows.Num() - 1)], TEXT("RollIdentity")))
			{
				UnitName = Row->Name;
			}
		}
	}
	if (Grades && !Grades->HasGrades() && Definition && Definition->Grades)
	{
		Grades->Config = Definition->Grades;
		Grades->Roll(FMath::Rand());
	}
}

TArray<FDTCorpseInfoGrade> ADTEnemyCharacter::GetGradeLines() const
{
	TArray<FDTCorpseInfoGrade> Lines;
	if (const UStatGradesConfig* Config = Grades ? Grades->Config.Get() : nullptr)
	{
		for (const FGradedStat& Stat : Config->Stats)
		{
			FDTCorpseInfoGrade Line;
			Line.Label = Stat.DisplayName;
			Line.Grade = Grades->GetGrade(Stat.Id);
			Line.GradeText = Config->GetGradeText(Line.Grade);
			Lines.Add(Line);
		}
	}
	return Lines;
}

void ADTEnemyCharacter::RefreshCorpseInfo(const FText& CostLine)
{
	FDTCorpseInfo Info;
	Info.Name = UnitName;
	Info.Rank = UEnum::GetDisplayValueAsText(Rank);
	Info.RankColor = RankStyle ? RankStyle->GetRankTextColor(Rank) : FLinearColor::White;
	Info.bElite = bElite;
	Info.CostLine = CostLine;
	Info.Grades = GetGradeLines();
	CorpseInfoData = Info;
	if (UDTCorpseInfoWidget* Widget = CorpseInfo ? Cast<UDTCorpseInfoWidget>(CorpseInfo->GetWidget()) : nullptr)
	{
		Widget->SetInfo(Info);
	}
}

float ADTEnemyCharacter::GetAttackDamage() const
{
	// Variant statuses (Reap Damage, Weakening Rot) scale it too.
	return Definition ? Definition->AttackDamage * DamageMultiplier * BuffDamageScale * UDTStatusComponent::GetValueOf(this, EDTStatus::DamageDealt) : 0.f;
}

void ADTEnemyCharacter::SetCombatBuff(float DamageScale, float AttackRateScale)
{
	BuffDamageScale = FMath::Max(0.f, DamageScale);
	BuffAttackRate = FMath::Max(0.05f, AttackRateScale);
}

float ADTEnemyCharacter::GetAttackInterval() const
{
	return Definition ? Definition->AttackInterval / BuffAttackRate : 0.f;
}

void ADTEnemyCharacter::ApplySoldierStats()
{
	// Canon: effective stat = base x grade x (1 + (rank - 1) x 0.5). Alive as an enemy it had its type's stats.
	const float RankFactor = RankStyle ? RankStyle->GetRankStatFactor(Rank) : 1.f;
	auto Factor = [this, RankFactor](FName Stat) { return (Grades ? Grades->GetMultiplier(Stat) : 1.f) * RankFactor; };
	if (Health)
	{
		Health->SetMaxHealthMultiplier(Factor(DTUnitStats::Vitality));
	}
	DamageMultiplier = Factor(DTUnitStats::Attack);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = (Definition ? Definition->MoveSpeed : Move->MaxWalkSpeed) * Factor(DTUnitStats::Speed);
	}
}

void ADTEnemyCharacter::ResetUnitStats()
{
	if (Health)
	{
		Health->SetMaxHealthMultiplier(1.f);
	}
	DamageMultiplier = 1.f;
	SetCombatBuff(1.f, 1.f);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		if (Definition)
		{
			Move->MaxWalkSpeed = Definition->MoveSpeed;
		}
	}
}

float ADTEnemyCharacter::GetAuraGlow() const
{
	if (!RankStyle)
	{
		return 0.f;
	}
	float Glow = RankStyle->GetLook(Rank).Glow;
	if (bSummonAura)
	{
		Glow *= RankStyle->SummonGlowScale;
	}
	if (bAimedAsCorpse && !bSummonAura)
	{
		Glow *= RankStyle->AimedGlowScale;
	}
	return Glow;
}

void ADTEnemyCharacter::ApplyAuraGlow()
{
	const float Glow = GetAuraGlow();
	if (CorpseRim)
	{
		CorpseRim->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
	if (CorpseMist)
	{
		CorpseMist->SetVariableFloat(TEXT("Glow"), Glow);
	}
}

bool ADTEnemyCharacter::IsInAttackRange(const AActor* Target, float ExtraTolerance) const
{
	if (!Target || !Definition)
	{
		return false;
	}
	return GetEdgeGap(Target) <= Definition->AttackRange + ExtraTolerance;
}

float ADTEnemyCharacter::GetEdgeGap(const AActor* Target) const
{
	if (!Target)
	{
		return BIG_NUMBER;
	}
	float MyRadius = 0.f;
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		MyRadius = Capsule->GetScaledCapsuleRadius();
	}
	float TargetRadius = 0.f;
	if (const ACharacter* TargetCharacter = Cast<ACharacter>(Target))
	{
		if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
		{
			TargetRadius = Capsule->GetScaledCapsuleRadius();
		}
	}
	return FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) - MyRadius - TargetRadius;
}

bool ADTEnemyCharacter::IsInChargeWindow(float EdgeGap, float TravelDistance, float Reach)
{
	// Rule (designer, 2026-11-12): the clip carries it TravelDistance forward; launched when the gap left is between
	// that distance and that distance plus its reach, it ends in reach of the target.
	return TravelDistance > 0.f && EdgeGap >= TravelDistance && EdgeGap <= TravelDistance + FMath::Max(0.f, Reach);
}

float ADTEnemyCharacter::SampleTravelProfile(const TArray<FVector2D>& Profile, float Time)
{
	if (Profile.Num() == 0)
	{
		return 0.f;
	}
	if (Time <= Profile[0].X)
	{
		return static_cast<float>(Profile[0].Y);
	}
	for (int32 Index = 1; Index < Profile.Num(); ++Index)
	{
		const FVector2D& A = Profile[Index - 1];
		const FVector2D& B = Profile[Index];
		if (Time <= B.X)
		{
			const double Span = B.X - A.X;
			return static_cast<float>(Span > 0.0 ? FMath::Lerp(A.Y, B.Y, (Time - A.X) / Span) : B.Y);
		}
	}
	return static_cast<float>(Profile.Last().Y);
}

void ADTEnemyCharacter::TickChargeMove()
{
	const float Step = GetWorldTimerManager().GetTimerRate(ChargeMoveTimer);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Length = ChargeAttack.Animation ? ChargeAttack.Animation->GetPlayLength() : 0.f;
	if (!bChargeAttacking || IsDead() || !Move || ChargeElapsed >= Length)
	{
		StopChargeMove();
		return;
	}
	ChargeElapsed += Step;
	const float Goal = SampleTravelProfile(ChargeAttack.TravelProfile, ChargeElapsed);
	const float Delta = Goal - ChargeTravelled;
	if (Delta > 0.f)
	{
		// Swept: it stops against the target or a wall instead of passing through.
		FHitResult Hit;
		Move->SafeMoveUpdatedComponent(ChargeDirection * Delta, GetActorRotation(), /*bSweep*/ true, Hit);
	}
	ChargeTravelled = Goal;
}

void ADTEnemyCharacter::StopChargeMove()
{
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
}

bool ADTEnemyCharacter::CanChargeAttack(const AActor* Target) const
{
	return Definition && Target && ChargeAttack.Animation && !bAttacking && !IsDead() && !bRooted && !bBeingRaised
		&& IsInChargeWindow(GetEdgeGap(Target), ChargeAttack.TravelDistance, Definition->AttackRange);
}

void ADTEnemyCharacter::StartChargeAttack(AActor* Target)
{
	if (!CanChargeAttack(Target))
	{
		return;
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s charge attack at %s from %.0f cm (clip covers %.0f cm)."), *GetName(), *GetNameSafe(Target),
		GetEdgeGap(Target), ChargeAttack.TravelDistance);
	StopIdleBreak();
	bAttacking = true;
	bChargeAttacking = true;
	AttackTarget = Target;
	// Played at its own speed: the distance it covers was measured at play rate 1. The clip plays in place and the
	// enemy is moved along its travel profile, straight at where the target stands now.
	PlaySlotAnimation(ChargeAttack.Animation, 1.f);
	ChargeDirection = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (ChargeDirection.IsNearlyZero())
	{
		ChargeDirection = GetActorForwardVector().GetSafeNormal2D();
	}
	ChargeElapsed = 0.f;
	ChargeTravelled = 0.f;
	GetWorldTimerManager().SetTimer(ChargeMoveTimer, this, &ADTEnemyCharacter::TickChargeMove, 1.f / 60.f, true);
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	OnAttackStarted.Broadcast(Target);
	const float Length = ChargeAttack.Animation->GetPlayLength();
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Clamp(ChargeAttack.HitTime, 0.01f, Length), false);
	GetWorldTimerManager().SetTimer(AttackEndTimer, this, &ADTEnemyCharacter::EndAttack, FMath::Max(0.02f, Length), false);
}

bool ADTEnemyCharacter::IsQuietForIdleBreak() const
{
	if (IsDead() || bAttacking || bBeingRaised || bRooted || GetVelocity().Size2D() > 10.f)
	{
		return false;
	}
	const ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController());
	return !AI || !AI->GetTarget();
}

float ADTEnemyCharacter::PickIdleBreakDelay() const
{
	const float Low = Definition ? FMath::Max(0.f, Definition->IdleBreakIntervalMin) : 10.f;
	const float High = Definition ? FMath::Max(Low, Definition->IdleBreakIntervalMax) : 20.f;
	return FMath::FRandRange(Low, High);
}

void ADTEnemyCharacter::TickIdleBreak()
{
	if (IdleBreakAnimations.Num() == 0)
	{
		return;
	}
	if (NextIdleBreakDelay < 0.f)
	{
		NextIdleBreakDelay = PickIdleBreakDelay(); // Clips given after BeginPlay.
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (!IsQuietForIdleBreak())
	{
		// Rule (designer, 2026-11-12): anything happening (a target, moving, a swing, a hit) restarts the count.
		StopIdleBreak();
		QuietTime = 0.f;
		return;
	}
	if (bPlayingIdleBreak)
	{
		if (Now >= IdleBreakEndTime)
		{
			bPlayingIdleBreak = false;
			QuietTime = 0.f;
			NextIdleBreakDelay = PickIdleBreakDelay();
		}
		return;
	}
	QuietTime += IdleBreakCheckInterval;
	if (QuietTime >= NextIdleBreakDelay)
	{
		UAnimSequenceBase* Clip = IdleBreakAnimations[FMath::RandRange(0, IdleBreakAnimations.Num() - 1)];
		if (Clip)
		{
			PlaySlotAnimation(Clip, 1.f);
			bPlayingIdleBreak = true;
			IdleBreakEndTime = Now + Clip->GetPlayLength();
			++IdleBreakCount;
			UE_LOG(LogDTEnemy, Log, TEXT("%s idle break %s after %.1f s of quiet."), *GetName(), *Clip->GetName(), QuietTime);
		}
		QuietTime = 0.f;
	}
}

void ADTEnemyCharacter::StopIdleBreak()
{
	if (bPlayingIdleBreak)
	{
		bPlayingIdleBreak = false;
		StopSlotAnimation();
	}
}

void ADTEnemyCharacter::PlaySlotAnimation(UAnimSequenceBase* Animation, float PlayRate)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* Anim = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (Animation && Anim)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(Animation, AnimSlot, AnimBlendTime, AnimBlendTime, PlayRate);
	}
}

void ADTEnemyCharacter::StopSlotAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (UAnimInstance* Anim = MeshComp ? MeshComp->GetAnimInstance() : nullptr)
	{
		Anim->StopSlotAnimation(AnimBlendTime, AnimSlot);
	}
}

float ADTEnemyCharacter::GetAttackPlayRate(const FDTEnemyAttackAnimation& Attack) const
{
	const float Windup = Definition ? Definition->AttackWindup / BuffAttackRate : 0.f;
	if (Attack.HitTime <= 0.f || Windup <= 0.f)
	{
		return 1.f;
	}
	// Rule: the blade meets the target when the damage lands, whatever the clip's own timing.
	const float Low = FMath::Max(0.05f, FMath::Min(MinAttackPlayRate, MaxAttackPlayRate));
	return FMath::Clamp(Attack.HitTime / Windup, Low, FMath::Max(Low, MaxAttackPlayRate));
}

void ADTEnemyCharacter::StartAttack(AActor* Target)
{
	if (!Definition || !Target || bAttacking || IsDead())
	{
		return;
	}
	StopIdleBreak();
	bAttacking = true;
	AttackTarget = Target;
	AttackHitsLanded = 0;
	PendingHitDelays.Reset();
	if (AttackAnimations.Num() > 0)
	{
		const FDTEnemyAttackAnimation& Attack = AttackAnimations[FMath::RandRange(0, AttackAnimations.Num() - 1)];
		const float Rate = GetAttackPlayRate(Attack);
		PlaySlotAnimation(Attack.Animation, Rate);
		// Follow-up hits (a double strike): each comes its own clip time after the previous one, at the play rate.
		float Previous = Attack.HitTime;
		for (const float Time : Attack.FollowUpHitTimes)
		{
			if (Time > Previous)
			{
				PendingHitDelays.Add((Time - Previous) / FMath::Max(0.05f, Rate));
				Previous = Time;
			}
		}
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	OnAttackStarted.Broadcast(Target);
	// Rule: the hit lands after the windup, so the player can read it and step out of reach.
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Max(0.01f, Definition->AttackWindup / BuffAttackRate), false);
}

void ADTEnemyCharacter::LandAttack()
{
	AActor* Target = AttackTarget.Get();
	if (Definition && Target && !IsDead() && IsInAttackRange(Target, Definition->AttackRangeTolerance))
	{
		const UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>();
		if (TargetHealth && !TargetHealth->IsDead())
		{
			const float Dealt = GetAttackDamage();
			UGameplayStatics::ApplyDamage(Target, Dealt, GetController(), this, UDamageType::StaticClass());
			// Voracious Frenzy: part of the damage dealt heals the attacker.
			const float Lifesteal = UDTStatusComponent::GetValueOf(this, EDTStatus::Lifesteal);
			if (Lifesteal > 0.f && Health)
			{
				Health->Heal(Dealt * Lifesteal, this);
			}
			if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackHitSounds))
			{
				UGameplayStatics::PlaySoundAtLocation(this, Sound, Target->GetActorLocation(), SoundVolume);
			}
			OnAttackHit.Broadcast(Target);
			++AttackHitsLanded;
		}
	}
	if (PendingHitDelays.Num() > 0 && !IsDead())
	{
		// The next swing of the same attack: still attacking, the recovery comes after the last one.
		const float Delay = PendingHitDelays[0];
		PendingHitDelays.RemoveAt(0);
		GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Max(0.01f, Delay), false);
		return;
	}
	if (bChargeAttacking)
	{
		return; // The charge attack ends with its clip (StartChargeAttack set the end), not after the recovery.
	}
	const float Recovery = Definition ? Definition->AttackRecovery / BuffAttackRate : 0.f;
	if (Recovery > 0.f)
	{
		GetWorldTimerManager().SetTimer(AttackEndTimer, this, &ADTEnemyCharacter::EndAttack, Recovery, false);
	}
	else
	{
		EndAttack();
	}
}

void ADTEnemyCharacter::EndAttack()
{
	bAttacking = false;
	bChargeAttacking = false;
	StopChargeMove();
	AttackTarget.Reset();
}

void ADTEnemyCharacter::ApplyRoot(float Duration)
{
	if (Duration <= 0.f || IsDead())
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	if (bRooted && Timers.GetTimerRemaining(RootTimer) >= Duration)
	{
		return;
	}
	bRooted = true;
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
	}
	Timers.SetTimer(RootTimer, this, &ADTEnemyCharacter::EndRoot, Duration, false);
}

void ADTEnemyCharacter::EndRoot()
{
	bRooted = false;
}

void ADTEnemyCharacter::HandleDamaged(int32 Amount, AActor* DamageInstigator)
{
	if (DamageInstigator && DamageInstigator != this)
	{
		LastAttacker = DamageInstigator;
	}
	if (IsDead())
	{
		return;
	}
	if (HitTakenSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitTakenSystem, GetActorLocation());
	}
	// In place, upper body only; never interrupts the swing (the attack montage keeps priority).
	if (HitReactAnimation && !bAttacking)
	{
		PlaySlotAnimation(HitReactAnimation, 1.f);
	}
}

void ADTEnemyCharacter::HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor)
{
	if (OverheadBar)
	{
		OverheadBar->SetValues(static_cast<float>(NewHealth), static_cast<float>(MaxHealth));
	}
}

void ADTEnemyCharacter::HandleDeath(AActor* Killer)
{
	// A fallen soldier loses its summon aura; its corpse shows the rank aura again (it keeps its army place).
	HideCorpseAura();
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	GetWorldTimerManager().ClearTimer(RootTimer);
	bAttacking = false;
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
	PendingHitDelays.Reset();
	bChargeAttacking = false;
	bPlayingIdleBreak = false;
	QuietTime = 0.f;
	bRooted = false;
	AttackTarget.Reset();
	if (OverheadBar)
	{
		OverheadBar->SetDead(true);
	}
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	// The corpse stays (Raise needs it) but no longer blocks anyone or any spell.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp)
	{
		StopSlotAnimation();
		float FallTime = 2.f; // Ragdoll: about the time it takes to settle.
		if (DeathAnimations.Num() > 0)
		{
			UAnimSequenceBase* Anim = DeathAnimations[FMath::RandRange(0, DeathAnimations.Num() - 1)];
			if (Anim)
			{
				MeshComp->PlayAnimation(Anim, /*bLooping*/ false);
				FallTime = Anim->GetPlayLength();
			}
		}
		// The rank aura lights up once the body lies still.
		if (RankStyle)
		{
			GetWorldTimerManager().SetTimer(CorpseAuraTimer, this, &ADTEnemyCharacter::ShowCorpseAura, FallTime + RankStyle->AuraDelay, false);
		}
		else
		{
			MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
			MeshComp->SetSimulatePhysics(true);
		}
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(DeathSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s died (killed by %s), corpse stays."), *GetName(), *GetNameSafe(Killer));
	OnDied.Broadcast(this);
}

void ADTEnemyCharacter::ShowCorpseAura()
{
	if (!RankStyle || !IsDead() || bBeingRaised)
	{
		return;
	}
	ShowRankAura(/*bSummon*/ false, RankStyle->AuraFadeInTime);
}

void ADTEnemyCharacter::ShowRankAura(bool bSummon, float FadeInTime)
{
	if (!RankStyle)
	{
		return;
	}
	HideCorpseAura();
	bSummonAura = bSummon;
	const FDTRankAuraLook& Look = RankStyle->GetLook(Rank);
	const float Glow = GetAuraGlow();
	// On the mesh the player sees (the AccuRIG body when there is one).
	USkeletalMeshComponent* Shown = GetShownMesh();
	if (!Shown)
	{
		return;
	}
	if (RankStyle->CorpseRimMaterial)
	{
		CorpseRim = UMaterialInstanceDynamic::Create(RankStyle->CorpseRimMaterial, this);
		CorpseRim->SetVectorParameterValue(TEXT("AuraColor"), Look.AuraColor);
		CorpseRim->SetVectorParameterValue(TEXT("EdgeColor"), Look.EdgeColor);
		CorpseRim->SetScalarParameterValue(TEXT("Glow"), Glow);
		CorpseRim->SetScalarParameterValue(TEXT("Fade"), 0.f);
		// A soldier: the cold summon palette washes over the whole body (a corpse keeps its own colours).
		CorpseRim->SetVectorParameterValue(TEXT("TintColor"), RankStyle->SummonTint);
		CorpseRim->SetScalarParameterValue(TEXT("TintOpacity"), bSummon ? RankStyle->SummonTintOpacity : 0.f);
		Shown->SetOverlayMaterial(CorpseRim);
	}
	else
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s: RankStyle has no CorpseRimMaterial, the corpse aura has no outline."), *GetName());
	}
	if (RankStyle->CorpseMistSystem)
	{
		// Our own component (not SpawnSystemAttached, which spawns nothing where the engine cannot render): it lives with
		// the corpse, its skeletal mesh sampling reads its attach parent.
		CorpseMist = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
		if (CorpseMist)
		{
			CorpseMist->SetAsset(RankStyle->CorpseMistSystem);
			CorpseMist->SetupAttachment(Shown);
			CorpseMist->SetAutoActivate(false);
			CorpseMist->RegisterComponent();
			CorpseMist->SetVariableLinearColor(TEXT("AuraColor"), Look.AuraColor);
			CorpseMist->SetVariableLinearColor(TEXT("EdgeColor"), Look.EdgeColor);
			CorpseMist->SetVariableFloat(TEXT("Glow"), Glow);
			CorpseMist->SetVariableFloat(TEXT("Fade"), 0.f);
			CorpseMist->Activate(/*bReset*/ true);
		}
	}
	else
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s: RankStyle has no CorpseMistSystem, the corpse aura has no mist."), *GetName());
	}
	bCorpseAuraShown = true;
	CorpseAuraFade = 0.f;
	AuraFadeDuration = FadeInTime;
	GetWorldTimerManager().SetTimer(CorpseAuraTimer, this, &ADTEnemyCharacter::TickCorpseAuraFade, 1.f / 30.f, true);
}

void ADTEnemyCharacter::TickCorpseAuraFade()
{
	const float FadeInTime = AuraFadeDuration;
	CorpseAuraFade = FadeInTime > KINDA_SMALL_NUMBER ? FMath::Min(1.f, CorpseAuraFade + (1.f / 30.f) / FadeInTime) : 1.f;
	if (CorpseRim)
	{
		CorpseRim->SetScalarParameterValue(TEXT("Fade"), CorpseAuraFade);
	}
	if (CorpseMist)
	{
		CorpseMist->SetVariableFloat(TEXT("Fade"), CorpseAuraFade);
	}
	if (CorpseAuraFade >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	}
}

void ADTEnemyCharacter::HideCorpseAura()
{
	GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	for (USkeletalMeshComponent* Comp : { GetMesh(), VisualMesh.Get() })
	{
		if (Comp && CorpseRim && Comp->GetOverlayMaterial() == CorpseRim)
		{
			Comp->SetOverlayMaterial(nullptr);
		}
	}
	CorpseRim = nullptr;
	if (CorpseMist)
	{
		CorpseMist->DestroyComponent();
		CorpseMist = nullptr;
	}
	bCorpseAuraShown = false;
	bSummonAura = false;
	CorpseAuraFade = 0.f;
}

void ADTEnemyCharacter::BeginRaise(AActor* InCommander, float Duration, float InRiseHeight)
{
	if (!InCommander)
	{
		UE_LOG(LogDTEnemy, Warning, TEXT("%s: BeginRaise without a commander, ignored."), *GetName());
		return;
	}
	if (!CanBeTakenAsCorpse())
	{
		UE_LOG(LogDTEnemy, Warning, TEXT("%s: BeginRaise on something that is not a corpse free to take, ignored."), *GetName());
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Each raised soldier takes one army slot (a fallen soldier revived keeps the one it has).
	if (UArmyComponent* Army = UArmyComponent::FindArmy(InCommander))
	{
		if (!Army->IsMember(this) && !Army->AddMember(this))
		{
			UE_LOG(LogDTEnemy, Warning, TEXT("%s: %s's army is full, the raise is cancelled."), *GetName(), *GetNameSafe(InCommander));
			return;
		}
	}
	Commander = InCommander;

	// Canon: a raised soldier stands where its body lay (the visible body, which a death throw may have carried away).
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	const FVector BodyLocation = GetCorpseLocation();
	RaiseLandLocation = UDTCombatLibrary::FindGroundBelow(World, BodyLocation, this) + FVector(0.f, 0.f, HalfHeight);

	SetAimedAsCorpse(false);
	bBeingRaised = true;
	RaiseElapsed = 0.f;
	RaiseDuration = FMath::Max(0.f, Duration);
	RaiseHeight = FMath::Max(0.f, InRiseHeight);
	RaiseDropElapsed = -1.f;

	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}

	// Bring the capsule under the body without moving the body the player sees: it rises from where it lies.
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp)
	{
		const FTransform BodyWorld = MeshComp->GetComponentTransform();
		if (MeshComp->IsSimulatingPhysics())
		{
			MeshComp->SetSimulatePhysics(false);
			if (Capsule)
			{
				MeshComp->AttachToComponent(Capsule, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
		MeshComp->SetWorldTransform(BodyWorld, false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}

	// Canon: it rises in the full corpse mist while its material gradually turns to the summon palette.
	ShowRankAura(/*bSummon*/ true, RaiseDuration);

	UE_LOG(LogDTEnemy, Log, TEXT("%s: raise started by %s (%.2f s, %.0f cm)."), *GetName(), *GetNameSafe(InCommander), RaiseDuration, RaiseHeight);

	if (RaiseDuration <= 0.f)
	{
		FinishRaise();
		return;
	}
	GetWorldTimerManager().SetTimer(RaiseTimer, this, &ADTEnemyCharacter::TickRaise, 1.f / 30.f, true);
}

void ADTEnemyCharacter::TickRaise()
{
	if (!bBeingRaised)
	{
		GetWorldTimerManager().ClearTimer(RaiseTimer);
		return;
	}
	const float Step = GetWorldTimerManager().GetTimerRate(RaiseTimer);
	RaiseElapsed += Step;
	// The body rises slowly (eased in and out) to RaiseHeight above where it will stand, and floats there.
	const float Alpha = GetRaiseProgress();
	const float Lift = RaiseHeight * FMath::SmoothStep(0.f, 1.f, Alpha);
	SetActorLocation(RaiseLandLocation + FVector(0.f, 0.f, Lift), false, nullptr, ETeleportType::TeleportPhysics);
	if (RaiseElapsed >= RaiseDuration)
	{
		FinishRaise();
	}
}

void ADTEnemyCharacter::FinishRaise()
{
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	if (!bBeingRaised)
	{
		return;
	}
	bBeingRaised = false;
	RaiseElapsed = RaiseDuration;
	RaiseDropElapsed = -1.f;

	// The commander is gone mid-raise: the body falls back as a plain corpse.
	if (!Commander.IsValid())
	{
		Commander.Reset();
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
		HideCorpseAura();
		ShowCorpseAura();
		UE_LOG(LogDTEnemy, Warning, TEXT("%s: its commander is gone, the raise failed and the corpse stays."), *GetName());
		return;
	}

	// The body stands up: back to the animated body on the capsule.
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		if (Capsule)
		{
			MeshComp->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	// Manual change after the Assignment 5 agent run: the visible AccuRIG body copies the animated one again (a new
	// anim instance on the body rebuilds the visible body's retarget instance without its retargeter: A-pose).
	ApplyVisualMesh();
	if (Capsule)
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	// Canon: base x grade x rank, at full health.
	ApplySoldierStats();
	if (Health)
	{
		if (Health->IsDead())
		{
			Health->Revive();
		}
		else
		{
			Health->ResetToMax();
		}
		if (OverheadBar)
		{
			OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
			OverheadBar->SetDead(false);
		}
	}

	// It drops from where it levitated to the ground under its body (gravity).
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Falling);
	}

	// The summon aura is fully in; once standing it keeps the light soldier mist (the outline stays).
	GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	CorpseAuraFade = 1.f;
	if (RankStyle && RankStyle->SummonMistSystem)
	{
		if (CorpseMist)
		{
			CorpseMist->DestroyComponent();
			CorpseMist = nullptr;
		}
		if (USkeletalMeshComponent* Shown = GetShownMesh())
		{
			const FDTRankAuraLook& Look = RankStyle->GetLook(Rank);
			CorpseMist = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
			if (CorpseMist)
			{
				CorpseMist->SetAsset(RankStyle->SummonMistSystem);
				CorpseMist->SetupAttachment(Shown);
				CorpseMist->SetAutoActivate(false);
				CorpseMist->RegisterComponent();
				CorpseMist->SetVariableLinearColor(TEXT("AuraColor"), Look.AuraColor);
				CorpseMist->SetVariableLinearColor(TEXT("EdgeColor"), Look.EdgeColor);
				CorpseMist->SetVariableFloat(TEXT("Glow"), GetAuraGlow());
				CorpseMist->SetVariableFloat(TEXT("Fade"), CorpseAuraFade);
				CorpseMist->Activate(/*bReset*/ true);
			}
		}
	}
	if (CorpseRim)
	{
		CorpseRim->SetScalarParameterValue(TEXT("Fade"), CorpseAuraFade);
	}
	if (CorpseMist)
	{
		CorpseMist->SetVariableFloat(TEXT("Fade"), CorpseAuraFade);
	}
	ApplyAuraGlow();

	// It fights for its commander now.
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}

	UE_LOG(LogDTEnemy, Log, TEXT("%s: raised, now a soldier of %s."), *GetName(), *GetNameSafe(Commander.Get()));
	OnRaised.Broadcast(this);
}

void ADTEnemyCharacter::ConsumeCorpse()
{
	if (!IsDead())
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	HideCorpseAura();
	SetAimedAsCorpse(false);
	bBeingRaised = false;
	// A fallen soldier eaten by Reap is gone for good: its army place frees up.
	if (UArmyComponent* Army = UArmyComponent::FindArmy(Commander.Get()))
	{
		Army->RemoveMember(this);
	}
	Commander.Reset();
	SetActorHiddenInGame(true);
	UE_LOG(LogDTEnemy, Log, TEXT("%s: corpse consumed."), *GetName());
}

void ADTEnemyCharacter::ResetEnemy()
{
	HideCorpseAura();
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	bBeingRaised = false;
	bNeverRaise = false;
	bAimedAsCorpse = false;
	RaiseDropElapsed = -1.f;
	// Back to its own side (debug reset): it leaves the player's army.
	if (UArmyComponent* Army = UArmyComponent::FindArmy(Commander.Get()))
	{
		Army->RemoveMember(this);
	}
	Commander.Reset();
	ResetUnitStats();
	if (CorpseInfo)
	{
		CorpseInfo->SetVisibility(false);
	}
	SetActorHiddenInGame(false);
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	GetWorldTimerManager().ClearTimer(RootTimer);
	bAttacking = false;
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
	PendingHitDelays.Reset();
	bChargeAttacking = false;
	bPlayingIdleBreak = false;
	QuietTime = 0.f;
	bRooted = false;
	AttackTarget.Reset();
	LastAttacker.Reset();
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
	}
	if (Health)
	{
		if (Health->IsDead())
		{
			Health->Revive();
		}
		else
		{
			Health->ResetToMax();
		}
	}
	if (OverheadBar && Health)
	{
		OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
		OverheadBar->SetDead(false);
	}
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}
}
