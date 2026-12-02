int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return 0;
	}
	int32 Full = Cost.Get(Corpse->Rank);
	// Canon: +10 per S grade, -10 per B grade.
	if (const UStatGradesComponent* Grades = Corpse->GetGrades())
	{
		Full += GradeCostStep * (Grades->CountGrade(EStatGrade::S) - Grades->CountGrade(EStatGrade::B));
	}
	Full = FMath::Max(0, Full);
	// Canon: one of your fallen soldiers comes back for 60 % of its raise cost, rounded down.
	const bool bOwnFallenSoldier = Caster && Corpse->GetCommander() == Caster;
	return bOwnFallenSoldier ? (Full * RevivePercent) / 100 : Full;
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse || CostLineText.IsEmpty())
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), GetRaiseCost(Caster, Corpse));
	return FText::Format(CostLineText, Args);
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	const ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	return Corpse ? GetRaiseCost(Caster, Corpse) : MAX_int32;
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Super::CanTake(Caster, Corpse, OutReason, OutMessage))
	{
		return false;
	}
	// A fallen soldier of this army keeps its place; any other corpse needs a free one.
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (Army && !Army->IsMember(Corpse) && Army->IsFull())
	{
		OutReason = DTGameplayTags::Fail_ArmyFull;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Max"), Army->MaxMembers);
		OutMessage = FText::Format(ArmyFullText, Args);
		return false;
	}
	const UResourcePoolComponent* Spirit = UResourcePoolComponent::FindPool(Caster, DTGameplayTags::Resource_Spirit);
	const int32 Price = GetRaiseCost(Caster, Corpse);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Rank"), UEnum::GetDisplayValueAsText(Corpse->Rank));
	Args.Add(TEXT("Cost"), Price);
	Args.Add(TEXT("Spirit"), Spirit ? Spirit->GetValue() : 0);
	Args.Add(TEXT("Max"), Spirit ? Spirit->GetMaxValue() : 0);
	// Designer, W2-GP-38: early on, a General costs more than the Spirit cap; say so clearly.
	if (!Spirit || Price > Spirit->GetMaxValue())
	{
		OutReason = DTGameplayTags::Fail_SpiritMaxTooLow;
		OutMessage = FText::Format(SpiritMaxTooLowText, Args);
		return false;
	}
	if (!Spirit->CanSpend(Price))
	{
		OutReason = DTGameplayTags::Fail_NotEnoughSpirit;
		OutMessage = FText::Format(NotEnoughSpiritText, Args);
		return false;
	}
	return true;
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired with no corpse to raise (it was taken meanwhile)."));
		return;
	}
	if (UArmyComponent* Army = UArmyComponent::FindArmy(Caster))
	{
		if (!Army->IsMember(Corpse) && !Army->AddMember(Corpse))
		{
			UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise: the army is full, %s stays a corpse."), *Corpse->GetName());
			return;
		}
	}
	const FVector Where = Corpse->GetCorpseLocation();
	Corpse->BeginRaise(Caster, LevitateTime, RiseHeight);
	SpawnSystemAt(Caster, RiseSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, RiseSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());
	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
}
