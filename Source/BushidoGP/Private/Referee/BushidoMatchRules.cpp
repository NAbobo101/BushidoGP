#include "Referee/BushidoMatchRules.h"

FBushidoClockState FBushidoMatchClock::Start(const FBushidoMatchSettings& S)
{
	FBushidoClockState State;
	State.TimeLeft = S.RoundLengths.Num() > 0 ? S.RoundLengths[0] : 0.f;
	State.bFinished = S.RoundLengths.Num() == 0;
	return State;
}

FBushidoClockState FBushidoMatchClock::Advance(const FBushidoClockState& In, float DeltaSeconds, const FBushidoMatchSettings& S,
	bool& bOutRoundEnded, bool& bOutRoundStarted)
{
	bOutRoundEnded = bOutRoundStarted = false;
	FBushidoClockState State = In;
	float Remaining = FMath::Max(DeltaSeconds, 0.f) * S.TimeScale;
	while (Remaining > 0.f && !State.bFinished)
	{
		const float Step = FMath::Min(Remaining, State.TimeLeft);
		State.TimeLeft -= Step;
		Remaining -= Step;
		if (State.TimeLeft > KINDA_SMALL_NUMBER)
		{
			break;
		}
		if (!State.bInterval)
		{
			bOutRoundEnded = true;
			if (State.Round + 1 >= S.RoundLengths.Num())
			{
				State.bFinished = true;
				State.TimeLeft = 0.f;
			}
			else
			{
				State.bInterval = true;
				State.TimeLeft = S.IntervalLength;
				if (S.IntervalLength <= 0.f)
				{
					State.TimeLeft = 0.f;
				}
			}
		}
		else
		{
			State.bInterval = false;
			++State.Round;
			State.TimeLeft = S.RoundLengths[State.Round];
			bOutRoundStarted = true;
		}
	}
	return State;
}

FString FBushidoMatchClock::Describe(const FBushidoClockState& State)
{
	if (State.bFinished)
	{
		return TEXT("FIM");
	}
	const int32 Secs = FMath::CeilToInt(State.TimeLeft);
	const FString Time = FString::Printf(TEXT("%02d:%02d"), Secs / 60, Secs % 60);
	return State.bInterval ? FString::Printf(TEXT("INTERVALO %s"), *Time) : FString::Printf(TEXT("R%d %s"), State.Round + 1, *Time);
}

int32 FBushidoRefereeRules::TickPassivity(FBushidoFightStats& Stats, float DeltaSeconds, const FBushidoMatchSettings& S)
{
	Stats.SinceAction += DeltaSeconds;
	if (Stats.SinceAction < S.PassivityGrace)
	{
		return 0;
	}
	Stats.Passivity = FMath::Min(Stats.Passivity + S.PassivityRise * DeltaSeconds, 1.f);
	if (Stats.Passivity < 1.f)
	{
		return 0;
	}
	// O arbitro interveio: medidor zera e a tolerancia recomeca.
	Stats.Passivity = 0.f;
	Stats.SinceAction = 0.f;
	if (Stats.Warnings < S.WarningsBeforeCard)
	{
		++Stats.Warnings;
		return 1;
	}
	++Stats.YellowCards;
	return 2;
}

void FBushidoRefereeRules::OnStrikeThrown(FBushidoFightStats& Stats, const FBushidoMatchSettings& S)
{
	++Stats.StrikesThrown;
	Stats.SinceAction = 0.f;
	Stats.Passivity = FMath::Max(Stats.Passivity - S.PassivityDropPerStrike, 0.f);
}

float FBushidoRefereeRules::Score(const FBushidoFightStats& St, const FBushidoMatchSettings& S)
{
	return St.DamageDealt * S.WeightDamage + St.Knockdowns * S.WeightKnockdown + St.NearFinishes * S.WeightNearFinish
		+ St.StrikesThrown * S.WeightInitiative - St.YellowCards * S.YellowCardPenalty;
}

FBushidoDecision FBushidoRefereeRules::Decide(const FBushidoFightStats& A, const FBushidoFightStats& B, const FBushidoMatchSettings& S)
{
	FBushidoDecision D;
	D.ScoreA = Score(A, S);
	D.ScoreB = Score(B, S);
	if (!FMath::IsNearlyEqual(D.ScoreA, D.ScoreB))
	{
		D.Winner = D.ScoreA > D.ScoreB ? 0 : 1;
		const FBushidoFightStats& W = D.Winner == 0 ? A : B;
		const FBushidoFightStats& L = D.Winner == 0 ? B : A;
		D.Reason = W.Knockdowns > L.Knockdowns ? TEXT("chegou mais perto de encerrar (knockdowns)")
			: W.NearFinishes > L.NearFinishes ? TEXT("deixou o oponente grogue")
			: W.DamageDealt > L.DamageDealt ? TEXT("mais dano")
			: L.YellowCards > W.YellowCards ? TEXT("oponente punido por passividade")
			: TEXT("mais iniciativa");
	}
	else if (A.StrikesThrown != B.StrikesThrown)
	{
		D.Winner = A.StrikesThrown > B.StrikesThrown ? 0 : 1;
		D.Reason = TEXT("empate desfeito pela iniciativa");
	}
	else
	{
		D.Winner = A.DamageDealt >= B.DamageDealt ? 0 : 1;
		D.Reason = TEXT("empate desfeito pelo dano");
	}
	return D;
}

void FBushidoRefereeRules::ResetToCenter(const FVector2D& A, const FVector2D& B, const FVector2D& Center, FVector2D& OutA, FVector2D& OutB)
{
	const FVector2D Mid = (A + B) * 0.5;
	OutA = A - Mid + Center;
	OutB = B - Mid + Center;
}
