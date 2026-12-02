#include "AimResolver.h"

FAimResult UAimResolver_Raw::Resolve(const FAimQuery& Query, const TArray<FAimCandidate>& Candidates) const
{
	FAimResult Result;
	Result.AimPoint = Query.TracePoint;
	Result.Target = Query.TraceActor;
	Result.bAssisted = false;
	return Result;
}

FAimResult UAimResolver_SoftTarget::Resolve(const FAimQuery& Query, const TArray<FAimCandidate>& Candidates) const
{
	const FVector Dir = Query.ViewDirection.GetSafeNormal();
	const float CosMax = FMath::Cos(FMath::DegreesToRadians(MaxAngleDegrees));

	const FAimCandidate* Best = nullptr;
	float BestCos = -1.f;
	for (const FAimCandidate& Candidate : Candidates)
	{
		if (!Candidate.Actor.IsValid())
		{
			continue;
		}
		const FVector ToTarget = Candidate.Point - Query.ViewOrigin;
		const float Along = FVector::DotProduct(ToTarget, Dir);
		if (Along <= 0.f || ToTarget.Size() > MaxTargetDistance)
		{
			continue; // Behind the camera or too far.
		}
		const float DistFromRay = (ToTarget - Along * Dir).Size();
		const float Cos = FVector::DotProduct(ToTarget.GetSafeNormal(), Dir);
		if (DistFromRay > MaxDistanceFromRay || Cos < CosMax)
		{
			continue;
		}
		if (Cos > BestCos)
		{
			BestCos = Cos;
			Best = &Candidate;
		}
	}

	if (!Best)
	{
		FAimResult Raw;
		Raw.AimPoint = Query.TracePoint;
		Raw.Target = Query.TraceActor;
		return Raw;
	}

	FAimResult Result;
	Result.AimPoint = Best->Point;
	Result.Target = Best->Actor;
	Result.bAssisted = Best->Actor != Query.TraceActor;
	return Result;
}
