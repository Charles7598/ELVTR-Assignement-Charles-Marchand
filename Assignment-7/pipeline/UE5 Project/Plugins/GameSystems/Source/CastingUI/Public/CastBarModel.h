#pragma once

#include "CoreMinimal.h"
#include "CastBarModel.generated.h"

/** What the cast bar shows. */
UENUM(BlueprintType)
enum class ECastBarState : uint8
{
	Hidden,
	Casting,
	Succeeded,
	Interrupted,
	Cancelled
};

/** How the cast time is written. */
UENUM(BlueprintType)
enum class ECastTimeFormat : uint8
{
	/** "0.6 / 1.75" */
	ElapsedOfTotal,
	/** "1.2" */
	Remaining
};

/** Every timing and size of the cast bar's states and pushback shards (cast-bar-spec.md sections 3 and 8). */
USTRUCT(BlueprintType)
struct CASTINGUI_API FCastBarTimings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float FadeInTime = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float SuccessFlashTime = 0.25f;

	/** Opacity of the success flash at its start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", ClampMax = "1"))
	float SuccessFlashOpacity = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float SuccessHoldTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float SuccessFadeTime = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float InterruptedHoldTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float CancelledHoldTime = 1.0f;

	/** Fade after Interrupted or Cancelled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", meta = (ClampMin = "0", Units = "s"))
	float EndFadeTime = 0.35f;

	/** The lost segment shows as a solid block for this long before breaking into shards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback", meta = (ClampMin = "0", Units = "s"))
	float PushFlashTime = 0.08f;

	/** Flight time of the shards (and of the delta label rise). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback", meta = (ClampMin = "0.01", Units = "s"))
	float PushBurstTime = 0.62f;

	/** The frame turns amber this long after the latest hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback", meta = (ClampMin = "0", Units = "s"))
	float PushFrameTintTime = 0.45f;

	/** Life of the "-1.5 s" label. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback", meta = (ClampMin = "0.01", Units = "s"))
	float PushDeltaTime = 0.7f;

	/** Rise of the "-1.5 s" label over its life, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback")
	float PushDeltaRise = 16.f;

	/** One shard per this many lost pixels... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "1"))
	float ShardPixelsPerShard = 40.f;

	/** ...but at least this many... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	int32 ShardMin = 3;

	/** ...and at most this many per burst. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	int32 ShardMax = 12;

	/** Shards created once; when all are flying, the oldest are recycled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	int32 ShardPoolSize = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards")
	FVector2D ShardSize = FVector2D(18.0, 40.0);

	/** Shard parallelogram slant, degrees (30 % skew ~ 16.7 degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards")
	float ShardSkewDegrees = 16.7f;

	/** Upward flight, pixels... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards")
	float ShardRise = 90.f;

	/** ...plus 0..this random. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	float ShardRiseRandom = 30.f;

	/** Sideways spread of the outermost shards, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards")
	float ShardSpread = 56.f;

	/** Random sideways jitter, +/- pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	float ShardSpreadRandom = 6.f;

	/** Spin of the outermost shards, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards")
	float ShardSpin = 160.f;

	/** Random spin, +/- degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	float ShardSpinRandom = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0"))
	float ShardEndScale = 0.6f;

	/** Shards stay opaque for this fraction of the flight, then fade linearly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shards", meta = (ClampMin = "0", ClampMax = "1"))
	float ShardOpaqueFraction = 0.15f;

	/** Bar shake on hit, pixels. 0 = off (designer kept the shards only; ~9 to try it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pushback", meta = (ClampMin = "0"))
	float ShakeAmplitude = 0.f;
};

/** Where a shard is at some point of its flight, relative to its start. */
struct CASTINGUI_API FCastBarShardPose
{
	FVector2D Offset = FVector2D::ZeroVector;
	float AngleDegrees = 0.f;
	float Scale = 1.f;
	float Opacity = 0.f;
};

/** The random part of one shard, rolled when its burst starts. */
struct CASTINGUI_API FCastBarShardSeed
{
	/** Position of the shard in its burst: -0.5 (left) .. 0.5 (right). */
	float U = 0.f;
	float SpreadJitter = 0.f;
	float RiseExtra = 0.f;
	float SpinJitter = 0.f;
};

/** Pure numbers of the cast bar, testable without a widget. */
struct CASTINGUI_API FCastingUIMath
{
	/** Shards for a lost segment: clamp(round(LostPixels / PixelsPerShard), Min, Max); 0 when nothing was lost. */
	static int32 ComputeShardCount(float LostPixels, float PixelsPerShard, int32 Min, int32 Max);

	/** "0.6 / 1.75" (elapsed 1 decimal, total 2), "1.75 / 1.75" when finished; or "1.2" remaining. */
	static FString FormatCastTime(float Elapsed, float Total, ECastTimeFormat Format, bool bFinished);

	/** "−1.5 s" (real minus sign, 1 decimal). */
	static FString FormatPushDelta(float AmountLost);

	/** Remaining / Duration, 0..1; 0 when nothing runs. */
	static float ComputeSwipePercent(float Remaining, float Duration);

	/** Angle of the swipe edge, degrees clockwise from 12 o'clock. */
	static float ComputeSwipeHandAngle(float Percent) { return (1.f - FMath::Clamp(Percent, 0.f, 1.f)) * 360.f; }

	/** u = (i + 0.5) / N - 0.5 for shard i of N. */
	static float ShardU(int32 Index, int32 Count);

	/** Pose of a shard Age seconds after its flight started (ease-out cubic move, spin, shrink, late fade). */
	static FCastBarShardPose EvaluateShard(const FCastBarShardSeed& Seed, const FCastBarTimings& Timings, float Age);
};

/**
 * State machine of the cast bar (what to show and how opaque), fed by casting events. Time is advanced by Tick,
 * so it can be tested without a world. The casting component stays the only source of truth for the progress.
 */
struct CASTINGUI_API FCastBarModel
{
	ECastBarState GetState() const { return State; }
	float GetTimeInState() const { return TimeInState; }

	/** Returns true when the state changed. */
	bool Start();
	bool Succeed();
	bool Interrupt();
	bool Cancel();

	/** A hit during the cast. AmountLost 0 = only the frame flashes. */
	void Pushback(float AmountLost);

	/** Advances time; returns true when the state changed (fade finished -> Hidden). */
	bool Tick(float DeltaSeconds, const FCastBarTimings& Timings);

	/** Opacity of the whole bar. */
	float GetOpacity(const FCastBarTimings& Timings) const;

	/** Opacity of the success flash (keeps playing over a new cast). */
	float GetSuccessFlashOpacity(const FCastBarTimings& Timings) const;

	/** True while the frame shows the pushback tint. */
	bool IsPushTinted(const FCastBarTimings& Timings) const;

	/** Seconds since the latest hit (large when none). */
	float GetTimeSincePush() const { return TimeSincePush; }

	/** Seconds since the latest hit that lost time (large when none). */
	float GetTimeSinceLoss() const { return TimeSinceLoss; }

	float GetLastAmountLost() const { return LastAmountLost; }

private:
	bool EnterState(ECastBarState NewState);

	ECastBarState State = ECastBarState::Hidden;
	float TimeInState = 0.f;
	float FadeInFrom = 0.f;
	float LastOpacity = 0.f;
	float TimeSinceFlash = 1000.f;
	float TimeSincePush = 1000.f;
	float TimeSinceLoss = 1000.f;
	float LastAmountLost = 0.f;
};
