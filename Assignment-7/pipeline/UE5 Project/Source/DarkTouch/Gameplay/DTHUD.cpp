#include "DTHUD.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "AimingComponent.h"
#include "CastingComponent.h"
#include "DarkTouchHUDWidget.h"
#include "HealthComponent.h"
#include "SpellDefinition.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void ADTHUD::BeginPlay()
{
	Super::BeginPlay();
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	const TSubclassOf<UDarkTouchHUDWidget> WidgetClass = HUDWidgetClass ? HUDWidgetClass : TSubclassOf<UDarkTouchHUDWidget>(UDarkTouchHUDWidget::StaticClass());
	HUDWidget = CreateWidget<UDarkTouchHUDWidget>(PC, WidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport(HUDZOrder);
		HUDWidget->BindToPawn(PC->GetPawn());
	}
}

void ADTHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
		HUDWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ADTHUD::DrawTextLine(const FString& Text, float& Y)
{
	DrawText(Text, TextColor, TextOrigin.X, Y, GEngine ? GEngine->GetSmallFont() : nullptr);
	Y += LineHeight;
}

void ADTHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(GetOwningPawn());
	if (!Player)
	{
		return;
	}

	if (!Player->PlayerConfig || !Player->PlayerConfig->bShowDebugHUD)
	{
		return;
	}

	float Y = TextOrigin.Y;
	const UAimingComponent* Aiming = Player->GetAiming();

	// Debug: the aimed target and its HP (players see enemy HP on the overhead bars).
	if (Aiming)
	{
		const FAimResult Aim = Aiming->ComputeAim();
		if (const AActor* Target = Aim.Target.Get())
		{
			if (const UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>())
			{
				DrawTextLine(FString::Printf(TEXT("Target %s  HP %d / %d%s"), *Target->GetActorNameOrLabel(), TargetHealth->GetHealth(), TargetHealth->GetMaxHealth(), Aim.bAssisted ? TEXT("  (assist)") : TEXT("")), Y);
			}
		}
	}

	Y += LineHeight;
	if (const UHealthComponent* Health = Player->GetHealth())
	{
		DrawTextLine(FString::Printf(TEXT("HP %d / %d%s"), Health->GetHealth(), Health->GetMaxHealth(), Health->IsDead() ? TEXT("  (DEAD - DTRevivePlayer)") : TEXT("")), Y);
	}
	if (Aiming)
	{
		DrawTextLine(FString::Printf(TEXT("Aim: %s"), *Aiming->GetActiveResolverName().ToString()), Y);
	}
	if (const UCastingComponent* Casting = Player->GetCasting())
	{
		if (Casting->IsCasting() && Casting->GetCurrentSpell())
		{
			DrawTextLine(FString::Printf(TEXT("Casting %s  %.2f / %.2f s"), *Casting->GetCurrentSpell()->DisplayName.ToString(), Casting->GetCastElapsed(), Casting->GetCastDuration()), Y);
		}
		else
		{
			DrawTextLine(TEXT("Casting -"), Y);
		}
		DrawTextLine(FString::Printf(TEXT("GCD %.2f s"), Casting->GetGCDRemaining()), Y);
		if (const USpellDefinition* Queued = Casting->GetQueuedSpell())
		{
			DrawTextLine(FString::Printf(TEXT("Queued %s"), *Queued->DisplayName.ToString()), Y);
		}
		if (Casting->GetLastCastEndReason().IsValid())
		{
			DrawTextLine(FString::Printf(TEXT("Last cast end: %s"), *Casting->GetLastCastEndReason().ToString()), Y);
		}
	}
	if (Player->IsStunned())
	{
		DrawTextLine(TEXT("STUNNED"), Y);
	}
}
