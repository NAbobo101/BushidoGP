#include "Combat/BushidoFallTypes.h"

FBushidoFallPlan FBushidoFallRules::Plan(const FBushidoDamageProfile& Damage)
{
	const float Head = FMath::Max(Damage.Head, 0.f);
	const float Body = FMath::Max(Damage.Body, 0.f);
	const float LegL = FMath::Max(Damage.LegLeft, 0.f);
	const float LegR = FMath::Max(Damage.LegRight, 0.f);

	FBushidoFallPlan Plan;
	const float Strongest = FMath::Max(FMath::Max(Head, Body), FMath::Max(LegL, LegR));
	if (Strongest <= KINDA_SMALL_NUMBER)
	{
		return Plan; // sem dano registrado: desaba para tras
	}
	Plan.Kind = Strongest == Head ? EBushidoFallKind::Collapse
		: Strongest == Body ? EBushidoFallKind::Forward
		: Strongest == LegL ? EBushidoFallKind::Left
		: EBushidoFallKind::Right;

	// Cabeca: vai para onde o golpe empurra (menos forte: o corpo mais desaba do que voa).
	// Corpo: dobra para a frente. Perna: tomba para o lado dela.
	const FVector2D Push = Damage.LastHitPush.IsNearlyZero() ? FVector2D(-1.f, 0.f) : Damage.LastHitPush.GetSafeNormal();
	FVector2D Dir = Push * Head * 0.6f + FVector2D(1.f, 0.f) * Body + FVector2D(0.f, -1.f) * LegL + FVector2D(0.f, 1.f) * LegR;
	if (Dir.IsNearlyZero())
	{
		Dir = Push;
	}
	Plan.LocalDirection = Dir.GetSafeNormal();
	return Plan;
}

float FBushidoFallRules::LimbFadeDelay(EBushidoFallKind Kind, EBushidoLimbGroup Group)
{
	using G = EBushidoLimbGroup;
	switch (Kind)
	{
	case EBushidoFallKind::Collapse: // pernas somem primeiro, o resto vem junto
		return Group == G::LegLeft || Group == G::LegRight ? 0.f : Group == G::Head ? 0.1f : Group == G::Spine ? 0.25f : 0.35f;
	case EBushidoFallKind::Forward: // dobra na cintura, depois os joelhos
		return Group == G::Spine ? 0.f : Group == G::Head ? 0.15f : Group == G::Arms ? 0.3f : 0.45f;
	case EBushidoFallKind::Left:
		return Group == G::LegLeft ? 0.f : Group == G::Spine ? 0.3f : Group == G::LegRight ? 0.5f : 0.4f;
	case EBushidoFallKind::Right:
		return Group == G::LegRight ? 0.f : Group == G::Spine ? 0.3f : Group == G::LegLeft ? 0.5f : 0.4f;
	}
	return 0.f;
}

float FBushidoFallRules::LimbStrength(EBushidoFallKind Kind, EBushidoLimbGroup Group, float Elapsed, float FadeTime)
{
	const float Fade = FMath::Max(FadeTime, 0.01f);
	const float Start = LimbFadeDelay(Kind, Group) * Fade;
	const float Ramp = Fade * 0.5f;
	return 1.f - FMath::Clamp((Elapsed - Start) / Ramp, 0.f, 1.f);
}

void FBushidoFallRules::BodySegment(const FVector& FeetWorld, float CanvasZ, const FVector& WorldDirection, const FBushidoFallSettings& Settings,
	FVector& OutFeet, FVector& OutHead)
{
	const FVector Dir = FVector(WorldDirection.X, WorldDirection.Y, 0.f).GetSafeNormal();
	OutFeet = FVector(FeetWorld.X, FeetWorld.Y, CanvasZ + Settings.BodyHeight);
	OutHead = OutFeet + Dir * Settings.BodyLength;
}

float FBushidoFallRules::SphereSegmentGap(const FVector& Point, float Radius, const FVector& A, const FVector& B, float SegmentRadius)
{
	return FVector::Dist(Point, FMath::ClosestPointOnSegment(Point, A, B)) - Radius - SegmentRadius;
}

EBushidoBodyOrientation FBushidoFallRules::Orientation(const FVector& Pelvis, const FVector& Head, const FVector& ThighLeft, const FVector& ThighRight)
{
	// Frente do peito = Direita x Cima (em pe, olhando +X: (0,1,0) x (0,0,1) = (1,0,0)).
	const FVector Up = (Head - Pelvis).GetSafeNormal();
	const FVector Right = (ThighRight - ThighLeft).GetSafeNormal();
	const FVector Chest = FVector::CrossProduct(Right, Up);
	return Chest.Z >= 0.f ? EBushidoBodyOrientation::FaceUp : EBushidoBodyOrientation::FaceDown;
}

int32 FBushidoFallRules::ChooseGetUp(const TArray<FBushidoGetUpVariant>& Variants, EBushidoBodyOrientation Orientation)
{
	int32 Fallback = INDEX_NONE;
	for (int32 i = 0; i < Variants.Num(); ++i)
	{
		if (!Variants[i].bAnyOrientation && Variants[i].Orientation == Orientation)
		{
			return i;
		}
		if (Variants[i].bAnyOrientation && Fallback == INDEX_NONE)
		{
			Fallback = i;
		}
	}
	return Fallback;
}

EBushidoFlinchPart FBushidoFallRules::FlinchPart(bool bBlocked, bool bHead, bool bLeg, float ImpactSideRight)
{
	if (bBlocked)
	{
		return EBushidoFlinchPart::Arms;
	}
	if (bLeg)
	{
		return ImpactSideRight >= 0.f ? EBushidoFlinchPart::LegRight : EBushidoFlinchPart::LegLeft;
	}
	return bHead ? EBushidoFlinchPart::Head : EBushidoFlinchPart::Torso;
}

const TCHAR* FBushidoFallRules::FlinchBone(EBushidoFlinchPart Part)
{
	switch (Part)
	{
	case EBushidoFlinchPart::Head: return TEXT("spine_05"); // peito alto + pescoco + cabeca: so a cabeca fica rigida demais (medido)
	case EBushidoFlinchPart::Torso: return TEXT("spine_02");
	case EBushidoFlinchPart::LegLeft: return TEXT("calf_l");
	case EBushidoFlinchPart::LegRight: return TEXT("calf_r");
	case EBushidoFlinchPart::Arms: return TEXT("clavicle_l");
	}
	return TEXT("spine_02");
}

float FBushidoFallRules::FlinchSpeed(float Damage, bool bBlocked, const FBushidoFlinchSettings& S)
{
	const float Speed = FMath::Min(FMath::Max(Damage, 0.f) * S.SpeedPerDamage, S.MaxSpeed);
	return bBlocked ? Speed * S.BlockedFraction : Speed;
}

float FBushidoFallRules::FlinchDuration(float Damage, const FBushidoFlinchSettings& S)
{
	return S.Duration + FMath::Max(Damage, 0.f) * S.DurationPerDamage;
}

float FBushidoFallRules::FlinchWeight(float Elapsed, float Duration)
{
	if (Elapsed < 0.f || Duration <= 0.f || Elapsed >= Duration)
	{
		return 0.f;
	}
	const float Attack = FMath::Min(0.05f, Duration * 0.2f);
	return Elapsed < Attack ? Elapsed / Attack : 1.f - FMath::SmoothStep(0.f, 1.f, (Elapsed - Attack) / (Duration - Attack));
}

float FBushidoFallRules::GetUpPlayRate(float BaseRate, float HeadDamageFraction)
{
	return FMath::Max(BaseRate, 0.1f) * FMath::Lerp(1.f, 0.6f, FMath::Clamp(HeadDamageFraction, 0.f, 1.f));
}
