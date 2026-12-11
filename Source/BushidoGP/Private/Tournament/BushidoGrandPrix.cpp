#include "Tournament/BushidoGrandPrix.h"

void FBushidoGrandPrix::Start(const TArray<FString>& Names, const FBushidoGPSettings& InSettings)
{
	Settings = InSettings;
	Fighters.Reset();
	Bouts.Reset();
	ReserveBout = INDEX_NONE;
	bReserveUsed = false;
	for (int32 i = 0; i < Names.Num(); ++i)
	{
		FBushidoGPFighter F;
		F.Name = Names[i];
		F.bReserve = i >= 8;
		Fighters.Add(F);
	}
	for (int32 i = 0; i + 1 < FMath::Min(8, Fighters.Num()); i += 2)
	{
		Bouts.Add({ 0, i, i + 1 });
	}
	// Luta reserva entre as quartas e as semis (o vencedor fica de prontidao).
	if (Fighters.Num() >= 10)
	{
		ReserveBout = Bouts.Add({ -1, 8, 9 });
	}
}

int32 FBushidoGrandPrix::NextBout() const
{
	for (int32 i = 0; i < Bouts.Num(); ++i)
	{
		if (Bouts[i].Winner == INDEX_NONE)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool FBushidoGrandPrix::ShouldWithdraw(const FBushidoGPFighter& F, const FBushidoGPSettings& S)
{
	return F.HeadDamage >= S.WithdrawHeadDamage || FMath::Max(F.LegLeft, F.LegRight) >= S.WithdrawLegDamage;
}

void FBushidoGrandPrix::Report(int32 BoutIndex, int32 WinnerSide, const FString& Method, const FBushidoBoutDamage& DamageA, const FBushidoBoutDamage& DamageB)
{
	if (!Bouts.IsValidIndex(BoutIndex) || Bouts[BoutIndex].Winner != INDEX_NONE)
	{
		return;
	}
	FBushidoGPBout& Bout = Bouts[BoutIndex];
	Bout.Winner = WinnerSide == 0 ? Bout.A : Bout.B;
	Bout.Method = Method;
	const int32 Loser = WinnerSide == 0 ? Bout.B : Bout.A;
	Fighters[Bout.Winner].Wins++;
	Fighters[Loser].bEliminated = true;

	// Dano persistente: soma o da luta e o vestiario recupera uma parte.
	auto Carry = [this](int32 Index, const FBushidoBoutDamage& D)
	{
		FBushidoGPFighter& F = Fighters[Index];
		F.HeadDamage = Recover(F.HeadDamage + D.Head, Settings);
		F.BodyDamage = Recover(F.BodyDamage + D.Body, Settings);
		F.LegLeft = Recover(F.LegLeft + D.LegLeft, Settings);
		F.LegRight = Recover(F.LegRight + D.LegRight, Settings);
	};
	Carry(Bout.A, DamageA);
	Carry(Bout.B, DamageB);

	TryAdvance();
}

void FBushidoGrandPrix::TryAdvance()
{
	for (int32 Round = 0; Round < 2; ++Round)
	{
		bool bDone = true, bNextExists = false;
		for (const FBushidoGPBout& B : Bouts)
		{
			bDone &= !(B.Round == Round && B.Winner == INDEX_NONE);
			bNextExists |= B.Round == Round + 1;
		}
		const bool bReserveReady = Round > 0 || !Bouts.IsValidIndex(ReserveBout) || Bouts[ReserveBout].Winner != INDEX_NONE;
		if (bDone && !bNextExists && bReserveReady)
		{
			BuildNextRound(Round + 1);
		}
	}
}

int32 FBushidoGrandPrix::ReplaceIfUnfit(int32 Index)
{
	if (!ShouldWithdraw(Fighters[Index], Settings))
	{
		return Index;
	}
	Fighters[Index].bWithdrawn = true;
	Fighters[Index].bEliminated = true;
	// Reserva: vencedor da luta reserva; senao qualquer reserva que nao lutou.
	if (!bReserveUsed && Bouts.IsValidIndex(ReserveBout) && Bouts[ReserveBout].Winner != INDEX_NONE
		&& !ShouldWithdraw(Fighters[Bouts[ReserveBout].Winner], Settings))
	{
		const int32 Reserve = Bouts[ReserveBout].Winner;
		Fighters[Reserve].bReserve = false; // agora e titular
		bReserveUsed = true;
		return Reserve;
	}
	return Index; // sem reserva: luta mesmo assim
}

void FBushidoGrandPrix::BuildNextRound(int32 Round)
{
	TArray<int32> Winners;
	for (const FBushidoGPBout& B : Bouts)
	{
		if (B.Round == Round - 1 && B.Winner >= 0)
		{
			Winners.Add(B.Winner);
		}
	}
	for (int32 i = 0; i + 1 < Winners.Num(); i += 2)
	{
		Bouts.Add({ Round, ReplaceIfUnfit(Winners[i]), ReplaceIfUnfit(Winners[i + 1]) });
	}
}

int32 FBushidoGrandPrix::Champion() const
{
	for (const FBushidoGPBout& B : Bouts)
	{
		if (B.Round == 2 && B.Winner >= 0)
		{
			return B.Winner;
		}
	}
	return INDEX_NONE;
}
