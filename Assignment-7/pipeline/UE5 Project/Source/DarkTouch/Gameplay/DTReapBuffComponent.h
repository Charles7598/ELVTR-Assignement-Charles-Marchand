#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DTReapBuffComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTReapBuffSignature, float, Duration);

/**
 * The Reap buff on the player's army (canon, base Reap with no variant): for Duration seconds, every soldier of the
 * owner's army heals HealPerSecond of its max health per second. A new Reap restarts it. Numbers come from the Reap
 * effect asset. Fractions of a point add up per soldier, so the heal is exact over the buff.
 */
UCLASS(ClassGroup = (DarkTouch), meta = (BlueprintSpawnableComponent))
class DARKTOUCH_API UDTReapBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTReapBuffComponent();

	/** The buff started (or restarted). */
	UPROPERTY(BlueprintAssignable, Category = "Reap|Events")
	FDTReapBuffSignature OnBuffStarted;

	/** Starts (or restarts) the buff. */
	UFUNCTION(BlueprintCallable, Category = "Reap")
	void StartBuff(float Duration, float HealPerSecond);

	UFUNCTION(BlueprintCallable, Category = "Reap")
	void StopBuff();

	UFUNCTION(BlueprintPure, Category = "Reap")
	float GetTimeLeft() const { return TimeLeft; }

	UFUNCTION(BlueprintPure, Category = "Reap")
	bool IsBuffActive() const { return TimeLeft > 0.f; }

	/** Advances the buff (called by TickComponent; tests call it directly). */
	void AdvanceTime(float DeltaSeconds);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float TimeLeft = 0.f;
	float HealRate = 0.f;
	/** Heal owed to each soldier that is still below one point. */
	TMap<TWeakObjectPtr<AActor>, float> PendingHeal;
};
