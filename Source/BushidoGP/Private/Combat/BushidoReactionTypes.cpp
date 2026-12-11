#include "Combat/BushidoReactionTypes.h"

#include "Core/BushidoGameplayTags.h"

FBushidoReaction FBushidoReaction::Scaled(float W) const
{
	FBushidoReaction R = *this;
	R.ForwardFold *= W; R.SideLean *= W; R.HeadBack *= W; R.HeadTurn *= W; R.HeadTilt *= W;
	R.LegSwing *= W; R.KneeBend *= W;
	return R;
}

FBushidoReaction FBushidoReactionRules::Choose(const FGameplayTag& Region, EBushidoStrikeTrajectory Trajectory, int32 ImpactSide, bool bBlocked,
	float Damage, float Daze, const FBushidoReactionSettings& S)
{
	using T = EBushidoStrikeTrajectory;
	const float Scale = FMath::Clamp(Damage / FMath::Max(S.ReferenceDamage, 1.f), S.MinScale, S.MaxScale)
		* (1.f + FMath::Clamp(Daze, 0.f, 1.f) * S.DazeAmplify) * S.Intensity;
	// Lado do impacto: +1 direita de quem apanha, -1 esquerda. Cabeca vai PARA LONGE do impacto;
	// tronco atingido no corpo curva PARA O LADO do impacto (referencia: ADR 0008).
	const float Side = static_cast<float>(FMath::Clamp(ImpactSide, -1, 1));
	FBushidoReaction R;

	if (bBlocked)
	{
		// Na guarda: recua poucos centimetros, sem perder a base.
		R.HeadBack = 4.f; R.ForwardFold = -2.f; R.Duration = 0.25f; R.KnockbackCm = 3.f; R.Name = TEXT("guarda");
		return R.Scaled(FMath::Min(Scale, 1.f));
	}

	const bool bHead = Region.MatchesTagExact(BushidoTags::Damage_Region_Head);
	const bool bLeg = Region.MatchesTagExact(BushidoTags::Damage_Region_Leg);
	if (bLeg)
	{
		// Chute baixo: a perna atingida balanca para tras, o joelho cede, o tronco inclina para o lado dela.
		R.LegSide = ImpactSide != 0 ? ImpactSide : 1;
		R.LegSwing = 18.f; R.KneeBend = 22.f; R.SideLean = 5.f * (R.LegSide > 0 ? -1.f : 1.f); R.ForwardFold = 3.f;
		R.Duration = 0.45f; R.KnockbackCm = 2.f; R.Name = TEXT("perna");
	}
	else if (bHead)
	{
		switch (Trajectory)
		{
		case T::Circular:	// cruzado/gancho/chute alto: cabeca gira e inclina para longe, tronco acompanha de lado
			R.HeadTurn = -28.f * Side;		// golpe pela direita gira o rosto para a esquerda
			R.HeadTilt = -14.f * Side;		// e a cabeca tomba para a esquerda
			R.SideLean = 8.f * Side;		// tronco acompanha para longe (golpe pela direita -> inclina a esquerda)
			R.HeadBack = 4.f;
			R.Duration = 0.5f; R.KnockbackCm = 8.f; R.Name = TEXT("cabeca circular");
			break;
		case T::Rising:		// uppercut: queixo sobe, costas arqueiam
			R.HeadBack = 26.f; R.ForwardFold = -9.f; R.Duration = 0.45f; R.KnockbackCm = 5.f; R.Name = TEXT("cabeca ascendente");
			break;
		case T::Downward:	// de cima (no caido): cabeca bate e vira
			R.HeadTurn = ImpactSide != 0 ? -20.f * Side : 20.f; R.HeadBack = -8.f; R.Duration = 0.35f; R.Name = TEXT("cabeca descendente");
			break;
		default:			// reto: cabeca chicoteia para tras, ombros recuam, passo atras
			R.HeadBack = 18.f; R.ForwardFold = -5.f; R.HeadTurn = -4.f * Side;
			R.Duration = 0.42f; R.KnockbackCm = 14.f; R.Name = TEXT("cabeca reto");
			break;
		}
	}
	else
	{
		switch (Trajectory)
		{
		case T::Circular:	// chute/gancho nas costelas: dobra de lado sobre o impacto e um pouco para a frente
			R.SideLean = -16.f * Side;	// curva o tronco para o lado atingido (pela direita -> inclina a direita)
			R.ForwardFold = 10.f; R.HeadBack = -5.f;
			R.Duration = 0.55f; R.KnockbackCm = 6.f; R.Name = TEXT("corpo circular");
			break;
		case T::Rising:		// joelhada: quadril sobe/recua, tronco dobra, cabeca baixa
			R.ForwardFold = 18.f; R.HeadBack = -10.f; R.Duration = 0.5f; R.KnockbackCm = 6.f; R.Name = TEXT("corpo ascendente");
			break;
		default:			// soco/teep na barriga: dobra para a frente, cabeca baixa
			R.ForwardFold = 22.f; R.HeadBack = -10.f; R.Duration = 0.55f; R.KnockbackCm = 10.f; R.Name = TEXT("corpo reto");
			break;
		}
	}
	R.Duration *= 1.f + FMath::Clamp(Daze, 0.f, 1.f) * 0.5f;
	// So golpe pesado faz dar o passo para tras (jab nao empurra ninguem); escala com o dano.
	R.KnockbackCm = Damage >= S.ReferenceDamage * 0.8f ? R.KnockbackCm * Scale : 0.f;
	return R.Scaled(Scale);
}

float FBushidoReactionRules::Envelope(float Elapsed, float Duration)
{
	if (Elapsed < 0.f || Duration <= 0.f || Elapsed >= Duration)
	{
		return 0.f;
	}
	const float Attack = FMath::Min(0.06f, Duration * 0.2f);
	const float Hold = FMath::Min(0.06f, Duration * 0.15f);
	if (Elapsed < Attack)
	{
		return FMath::SmoothStep(0.f, 1.f, Elapsed / Attack);
	}
	if (Elapsed < Attack + Hold)
	{
		return 1.f;
	}
	return 1.f - FMath::SmoothStep(0.f, 1.f, (Elapsed - Attack - Hold) / (Duration - Attack - Hold));
}
