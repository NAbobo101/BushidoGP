#include "Combat/BushidoGetUpTypes.h"

float FBushidoGetUpPlan::TotalTime() const
{
	float Total = 0.f;
	for (const FBushidoGetUpStep& S : Steps)
	{
		Total += S.Duration;
	}
	return Total;
}

float FBushidoGetUpPlan::TimeOnGround() const
{
	float Total = 0.f;
	float OnGround = 0.f;
	for (const FBushidoGetUpStep& S : Steps)
	{
		Total += S.Duration;
		if (FBushidoGetUpRules::CountsAsDowned(S.Phase))
		{
			OnGround = Total;
		}
	}
	return OnGround;
}

FBushidoGetUpPlan FBushidoGetUpRules::Plan(const FBushidoGetUpInput& In, const FBushidoGetUpSettings& S)
{
	FBushidoGetUpPlan Plan;
	const float Groggy = FMath::Clamp(In.Groggy, 0.f, 1.f);
	const float LegL = FMath::Clamp(In.LegLeft, 0.f, 1.f);
	const float LegR = FMath::Clamp(In.LegRight, 0.f, 1.f);
	const float Stamina = FMath::Clamp(In.Stamina, 0.f, 1.f);

	Plan.Style = (Groggy >= S.RopesGroggy && In.DistanceToRopes <= S.RopesDistance) ? EBushidoGetUpStyle::Ropes
		: In.Orientation == EBushidoBodyOrientation::FaceDown ? EBushidoGetUpStyle::Turtle
		: EBushidoGetUpStyle::TechnicalStandUp;
	Plan.SupportSide = LegL > LegR ? 1 : (LegR > LegL ? -1 : 1);
	Plan.bStumbles = Groggy >= S.StumbleGroggy;

	// Tudo fica mais lento com cabeca, perna e gas; o instavel pesa mais na cabeca.
	const float Slow = 1.f + Groggy * S.GroggySlowdown + FMath::Max(LegL, LegR) * S.LegSlowdown + (1.f - Stamina) * S.ExhaustedSlowdown;
	const float RisingStyle = Plan.Style == EBushidoGetUpStyle::Ropes ? 1.3f : 1.f;   // puxar pelas cordas e mais lento
	const float TurningStyle = Plan.Style == EBushidoGetUpStyle::Turtle ? 1.2f : 1.f; // virar de brucos demora mais

	auto Add = [&Plan](EBushidoGetUpPhase Phase, float Duration) { Plan.Steps.Add({ Phase, Duration }); };
	Add(EBushidoGetUpPhase::Turning, S.TurningTime * Slow * TurningStyle);
	Add(EBushidoGetUpPhase::Base, S.BaseTime * Slow);
	if (Plan.bStumbles)
	{
		// Tenta subir, as pernas nao seguram, volta para a base.
		Add(EBushidoGetUpPhase::Rising, S.RisingTime * 0.5f * Slow * RisingStyle);
		Add(EBushidoGetUpPhase::Base, S.BaseTime * Slow);
	}
	Add(EBushidoGetUpPhase::Rising, S.RisingTime * Slow * RisingStyle);
	Add(EBushidoGetUpPhase::Unsteady, S.UnsteadyTime * (1.f + 2.f * Groggy));
	return Plan;
}

bool FBushidoGetUpRules::CountsAsDowned(EBushidoGetUpPhase Phase)
{
	return Phase == EBushidoGetUpPhase::Turning || Phase == EBushidoGetUpPhase::Base;
}

bool FBushidoGetUpRules::CanUpkick(EBushidoGetUpPhase Phase, EBushidoGetUpStyle Style)
{
	return Phase == EBushidoGetUpPhase::None || (Phase == EBushidoGetUpPhase::Base && Style == EBushidoGetUpStyle::TechnicalStandUp);
}
