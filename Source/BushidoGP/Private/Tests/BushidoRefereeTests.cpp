#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Referee/BushidoMatchRules.h"
#include "Referee/BushidoReferee.h"

// Arbitro e juizes (GDD): relogio 10/5/5, cartao amarelo por passividade, julgamento global, reset de centro.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoClockTest, "Bushido.Referee.Rules.Clock", BushidoTest::Flags)
bool FBushidoClockTest::RunTest(const FString&)
{
	FBushidoMatchSettings S;
	FBushidoClockState C = FBushidoMatchClock::Start(S);
	TestEqual(TEXT("Round 1 de 10 min"), C.TimeLeft, 600.f);
	TestEqual(TEXT("Mostra R1 10:00"), FBushidoMatchClock::Describe(C), FString(TEXT("R1 10:00")));
	bool bEnd = false, bStart = false;
	C = FBushidoMatchClock::Advance(C, 600.f, S, bEnd, bStart);
	TestTrue(TEXT("Fim do round 1 vai para o intervalo"), bEnd && C.bInterval && C.TimeLeft == 120.f);
	C = FBushidoMatchClock::Advance(C, 120.f, S, bEnd, bStart);
	TestTrue(TEXT("Round 2 de 5 min"), bStart && C.Round == 1 && C.TimeLeft == 300.f);
	C = FBushidoMatchClock::Advance(C, 300.f + 120.f + 300.f, S, bEnd, bStart);
	TestTrue(TEXT("Depois do 3o round acabou"), C.bFinished);

	FBushidoMatchSettings Fast = S;
	Fast.TimeScale = 10.f;
	FBushidoClockState F = FBushidoMatchClock::Advance(FBushidoMatchClock::Start(Fast), 60.f, Fast, bEnd, bStart);
	TestTrue(TEXT("Tempo acelerado x10: 1 min real fecha o round de 10"), bEnd && F.bInterval);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoPassivityTest, "Bushido.Referee.Rules.YellowCard", BushidoTest::Flags)
bool FBushidoPassivityTest::RunTest(const FString&)
{
	FBushidoMatchSettings S;
	FBushidoFightStats Idle;
	int32 Warnings = 0, Cards = 0;
	for (float T = 0.f; T < 70.f; T += 0.05f)
	{
		const int32 R = FBushidoRefereeRules::TickPassivity(Idle, 0.05f, S);
		Warnings += R == 1;
		Cards += R == 2;
	}
	AddInfo(FString::Printf(TEXT("70 s parado: %d advertencia(s), %d cartao(oes)"), Warnings, Cards));
	TestEqual(TEXT("Primeiro a advertencia"), Warnings, 1);
	TestEqual(TEXT("Depois o cartao amarelo"), Cards, 1);

	FBushidoFightStats Active;
	int32 ActiveCards = 0;
	for (float T = 0.f; T < 70.f; T += 0.05f)
	{
		if (FMath::Fmod(T, 5.f) < 0.05f)
		{
			FBushidoRefereeRules::OnStrikeThrown(Active, S);
		}
		ActiveCards += FBushidoRefereeRules::TickPassivity(Active, 0.05f, S) > 0;
	}
	TestEqual(TEXT("Quem golpeia a cada 5 s nao e punido"), ActiveCards, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoJudgingTest, "Bushido.Referee.Rules.Judging", BushidoTest::Flags)
bool FBushidoJudgingTest::RunTest(const FString&)
{
	const FBushidoMatchSettings S;
	FBushidoFightStats Volume, Finisher;
	Volume.DamageDealt = 60.f; Volume.StrikesThrown = 80;
	Finisher.DamageDealt = 40.f; Finisher.StrikesThrown = 30; Finisher.Knockdowns = 1; Finisher.NearFinishes = 1;
	const FBushidoDecision D = FBushidoRefereeRules::Decide(Volume, Finisher, S);
	AddInfo(FString::Printf(TEXT("volume %.0f x quase-encerrou %.0f: %s"), D.ScoreA, D.ScoreB, *D.Reason));
	TestEqual(TEXT("Quem chegou mais perto de encerrar vence o volume"), D.Winner, 1);

	FBushidoFightStats A, B;
	A.DamageDealt = 30.f; B.DamageDealt = 25.f; A.YellowCards = 1;
	TestEqual(TEXT("Cartao amarelo vira luta apertada"), FBushidoRefereeRules::Decide(A, B, S).Winner, 1);

	FBushidoFightStats C, E;
	C.StrikesThrown = 10; E.StrikesThrown = 10; C.DamageDealt = 5.f; E.DamageDealt = 5.f;
	E.StrikesThrown = 11; E.DamageDealt = 5.f - 0.3f; // mesmo placar, mais iniciativa
	TestEqual(TEXT("Sempre ha vencedor (empate -> iniciativa)"), FBushidoRefereeRules::Decide(C, E, S).Winner, 1);

	FVector2D NA, NB;
	FBushidoRefereeRules::ResetToCenter(FVector2D(250.f, 10.f), FVector2D(180.f, 10.f), FVector2D(0.f, 0.f), NA, NB);
	TestTrue(TEXT("Reset: mesma distancia entre eles"), FMath::IsNearlyEqual((NA - NB).Size(), 70.f));
	TestTrue(TEXT("Reset: centro entre os dois"), ((NA + NB) * 0.5).IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRefereeWorldTest, "Bushido.Referee.World.ShortFight", BushidoTest::Flags)
bool FBushidoRefereeWorldTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(100.f);
	FBushidoMatchSettings S;
	S.RoundLengths = { 8.f, 4.f, 4.f };
	S.IntervalLength = 2.f;
	S.PassivityGrace = 2.f;
	S.PassivityRise = 0.5f;
	UBushidoReferee* Ref = NewObject<UBushidoReferee>();
	Ref->Init(Arena.A, Arena.B, S, FVector::ZeroVector);

	bool bBlockedInInterval = false;
	float SinceJab = 10.f;
	for (float T = 0.f; T < 25.f && !Ref->IsFinished(); T += UBushidoReferee::Step)
	{
		SinceJab += UBushidoReferee::Step;
		if (Ref->GetClock().bInterval)
		{
			bBlockedInInterval |= !Arena.A->TryStrike(EBushidoStrikeType::Jab);
		}
		else if (SinceJab > 1.5f)
		{
			Arena.A->TryStrike(EBushidoStrikeType::Jab); // A ataca; B fica parado
			SinceJab = 0.f;
		}
		Ref->Tick(UBushidoReferee::Step);
		Arena.Tick(UBushidoReferee::Step);
	}
	const FBushidoFightStats& SA = Ref->GetStats(0);
	const FBushidoFightStats& SB = Ref->GetStats(1);
	AddInfo(FString::Printf(TEXT("A: %d golpes, dano %.0f | B: %d advertencia(s), %d cartao(oes) | decisao: %s (%.0f x %.0f) %s"),
		SA.StrikesThrown, SA.DamageDealt, SB.Warnings, SB.YellowCards, Ref->GetDecision().Winner == 0 ? TEXT("A") : TEXT("B"),
		Ref->GetDecision().ScoreA, Ref->GetDecision().ScoreB, *Ref->GetDecision().Reason));
	TestTrue(TEXT("A luta acabou no tempo"), Ref->IsFinished());
	TestTrue(TEXT("No intervalo ninguem golpeia"), bBlockedInInterval);
	TestTrue(TEXT("Quem ficou parado levou advertencia/cartao"), SB.Warnings + SB.YellowCards > 0);
	TestEqual(TEXT("Juizes dao a vitoria a quem atacou"), Ref->GetDecision().Winner, 0);
	TestEqual(TEXT("Quem atacou nao foi punido"), SA.YellowCards, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRefereeResetTest, "Bushido.Referee.World.ResetCenter", BushidoTest::Flags)
bool FBushidoRefereeResetTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(100.f);
	Arena.A->SetActorLocation(FVector(180.f, 30.f, 200.f));
	Arena.B->SetActorLocation(FVector(270.f, 30.f, 200.f)); // B encostado nas cordas
	FBushidoMatchSettings S;
	S.RopeStallTime = 2.f;
	UBushidoReferee* Ref = NewObject<UBushidoReferee>();
	Ref->Init(Arena.A, Arena.B, S, FVector::ZeroVector);
	const float Gap = FVector::Dist2D(Arena.A->GetActorLocation(), Arena.B->GetActorLocation());
	for (float T = 0.f; T < 4.f && Ref->GetResets() == 0; T += UBushidoReferee::Step)
	{
		Arena.B->AddMovementInput(FVector(1.f, 0.f, 0.f), 1.f); // fica forcando as cordas
		Ref->Tick(UBushidoReferee::Step);
		Arena.Tick(UBushidoReferee::Step);
	}
	const FVector Mid = (Arena.A->GetActorLocation() + Arena.B->GetActorLocation()) * 0.5;
	AddInfo(FString::Printf(TEXT("resets %d; meio entre eles em (%.0f, %.0f); distancia %.0f (antes %.0f)"), Ref->GetResets(), Mid.X, Mid.Y,
		FVector::Dist2D(Arena.A->GetActorLocation(), Arena.B->GetActorLocation()), Gap));
	TestTrue(TEXT("Travou nas cordas sem golpe: o arbitro levou ao centro"), Ref->GetResets() > 0);
	TestTrue(TEXT("Agora estao no centro"), FVector2D(Mid).Size() < 40.f);
	TestFalse(TEXT("Ninguem mais nas cordas"), Arena.B->IsAgainstRopes());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
