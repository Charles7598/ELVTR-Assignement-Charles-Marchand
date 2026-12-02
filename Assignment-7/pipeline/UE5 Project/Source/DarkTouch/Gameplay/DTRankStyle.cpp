#include "DTRankStyle.h"

const FDTRankAuraLook& UDTRankStyle::GetLook(EDTRank Rank) const
{
	switch (Rank)
	{
	case EDTRank::Asset: return Asset;
	case EDTRank::Ace: return Ace;
	case EDTRank::General: return General;
	default: return Shadow;
	}
}

FLinearColor UDTRankStyle::GetRankTextColor(EDTRank Rank) const
{
	const FDTRankAuraLook& Look = GetLook(Rank);
	return Look.AuraColor.GetLuminance() < 0.1f ? Look.EdgeColor : Look.AuraColor;
}

EUIKitBadgeShape UDTRankStyle::GetBarSymbol(EDTRank Rank) const
{
	switch (Rank)
	{
	case EDTRank::Asset: return AssetSymbol;
	case EDTRank::Ace: return AceSymbol;
	case EDTRank::General: return GeneralSymbol;
	default: return ShadowSymbol;
	}
}
