#include "Combat/BushidoCombatTypes.h"
#include "Core/BushidoGameplayTags.h"

FBushidoHitOutcome FBushidoCombatRules::ResolveHit(const FBushidoStrikeSpec& Strike, const FGameplayTagContainer& DefenderTags)
{
	FBushidoHitOutcome Out;
	Out.Damage = FMath::Max(Strike.Damage, 0.f);

	const bool bDefenderDowned = DefenderTags.HasTag(BushidoTags::State_Ground_Downed);
	const bool bHeadBlocked = Strike.Region == BushidoTags::Damage_Region_Head && DefenderTags.HasTag(BushidoTags::State_Guard_High);
	const bool bBodyBlocked = Strike.Region == BushidoTags::Damage_Region_Body && DefenderTags.HasTag(BushidoTags::State_Guard_Low);

	if (!bDefenderDowned && (bHeadBlocked || bBodyBlocked))
	{
		Out.bBlocked = true;
		Out.DefenderStaminaDrain = Out.Damage * BlockStaminaDrainFraction;
		Out.Damage *= BlockedDamageFraction;
	}
	return Out;
}

float FBushidoCombatRules::SphereCapsuleGap(const FVector& Point, float Radius, const FVector& CapsuleCenter, float CapsuleRadius, float CapsuleHalfHeight)
{
	const float SegmentHalf = FMath::Max(CapsuleHalfHeight - CapsuleRadius, 0.f);
	const FVector A = CapsuleCenter - FVector(0.f, 0.f, SegmentHalf);
	const FVector B = CapsuleCenter + FVector(0.f, 0.f, SegmentHalf);
	const FVector Closest = FMath::ClosestPointOnSegment(Point, A, B);
	return FVector::Dist(Point, Closest) - Radius - CapsuleRadius;
}

bool FBushidoCombatRules::SphereTouchesCapsule(const FVector& Point, float Radius, const FVector& CapsuleCenter, float CapsuleRadius, float CapsuleHalfHeight)
{
	return SphereCapsuleGap(Point, Radius, CapsuleCenter, CapsuleRadius, CapsuleHalfHeight) <= 0.f;
}
