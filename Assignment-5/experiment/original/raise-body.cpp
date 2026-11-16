void ADTEnemyCharacter::BeginRaise(AActor* InCommander, float Duration, float InRiseHeight)
{
	if (!IsDead() || bBeingRaised || IsHidden())
	{
		return;
	}
	Commander = InCommander;
	bBeingRaised = true;
	SetAimedAsCorpse(false);
	RaiseElapsed = 0.f;
	RaiseDropElapsed = -1.f;
	RaiseDuration = FMath::Max(0.f, Duration);
	RaiseHeight = FMath::Max(0.f, InRiseHeight);
	// It will stand where its body lies (a thrown body landed away from where it died), on the ground.
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Ground = UDTCombatLibrary::FindGroundBelow(GetWorld(), GetCorpseLocation(), this);
	RaiseLandLocation = Ground + FVector(0.f, 0.f, HalfHeight);
	GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	// The summon aura (rank colours, cold palette) fades in during the levitation; the rank mist swirls around it.
	ShowRankAura(/*bSummon*/ true, RaiseDuration);
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s is being raised by %s (%.1f s)."), *GetName(), *GetNameSafe(InCommander), RaiseDuration);
	if (RaiseDuration <= 0.f)
	{
		FinishRaise();
		return;
	}
	GetWorldTimerManager().SetTimer(RaiseTimer, this, &ADTEnemyCharacter::TickRaise, 1.f / 30.f, true);
}

void ADTEnemyCharacter::TickRaise()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	constexpr float Step = 1.f / 30.f;
	if (bBeingRaised)
	{
		RaiseElapsed += Step;
		// The body rises slowly over the first 40 % of the raise, then hangs in the air.
		const float RiseAlpha = FMath::SmoothStep(0.f, 0.4f, GetRaiseProgress());
		if (MeshComp)
		{
			MeshComp->SetRelativeLocation(BodyMeshOffset.GetLocation() + FVector(0.f, 0.f, RaiseHeight * RiseAlpha));
		}
		if (RaiseElapsed >= RaiseDuration)
		{
			FinishRaise();
		}
		return;
	}
	// Landed: the standing body drops from the air to the ground.
	constexpr float DropTime = 0.2f;
	RaiseDropElapsed += Step;
	const float DropAlpha = FMath::Clamp(RaiseDropElapsed / DropTime, 0.f, 1.f);
	if (MeshComp)
	{
		MeshComp->SetRelativeLocation(BodyMeshOffset.GetLocation() + FVector(0.f, 0.f, RaiseHeight * (1.f - DropAlpha * DropAlpha)));
	}
	if (DropAlpha >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(RaiseTimer);
		RaiseDropElapsed = -1.f;
	}
}

void ADTEnemyCharacter::FinishRaise()
{
	bBeingRaised = false;
	RaiseElapsed = RaiseDuration;
	// Back on its feet: the animation blueprint again (idle), standing where its body was, still in the air.
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		MeshComp->SetRelativeLocation(BodyMeshOffset.GetLocation() + FVector(0.f, 0.f, RaiseHeight));
		if (BodyAnimClass)
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	// The visible body copies the animated one again (its retarget instance is rebuilt with the anim blueprint).
	ApplyVisualMesh();
	SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
	}
	// A soldier: its own stats now (grades and rank), at full health.
	ApplySoldierStats();
	if (Health && Health->IsDead())
	{
		Health->Revive();
	}
	if (OverheadBar && Health)
	{
		OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
		OverheadBar->SetDead(false);
	}
	LastAttacker.Reset();
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}
	// It rose in the full corpse mist; standing, it keeps a light one (designer, 2026-11-11: ten times fewer and
	// smaller tongues). The outline overlay stays.
	if (CorpseMist && RankStyle && RankStyle->SummonMistSystem && CorpseMist->GetAsset() != RankStyle->SummonMistSystem)
	{
		const FDTRankAuraLook& Look = RankStyle->GetLook(Rank);
		CorpseMist->SetAsset(RankStyle->SummonMistSystem);
		CorpseMist->SetVariableLinearColor(TEXT("AuraColor"), Look.AuraColor);
		CorpseMist->SetVariableLinearColor(TEXT("EdgeColor"), Look.EdgeColor);
		CorpseMist->SetVariableFloat(TEXT("Glow"), GetAuraGlow());
		CorpseMist->SetVariableFloat(TEXT("Fade"), 1.f);
		CorpseMist->Activate(/*bReset*/ true);
	}
	// The aura is fully there when it lands.
	CorpseAuraFade = 1.f;
	TickCorpseAuraFade();
	RaiseDropElapsed = 0.f;
	if (!GetWorldTimerManager().IsTimerActive(RaiseTimer))
	{
		GetWorldTimerManager().SetTimer(RaiseTimer, this, &ADTEnemyCharacter::TickRaise, 1.f / 30.f, true);
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s raised: it fights for %s."), *GetName(), *GetNameSafe(Commander.Get()));
	OnRaised.Broadcast(this);
}
