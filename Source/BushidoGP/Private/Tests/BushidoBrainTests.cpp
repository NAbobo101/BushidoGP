#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Fighters/BushidoFighterBrain.h"
#include "Referee/BushidoReferee.h"

// IA do lutador: decisao pura deterministica + lutas inteiras com o arbitro.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoBrainRulesTest, "Bushido.AI.Rules", BushidoTest::Flags)
bool FBushidoBrainRulesTest::RunTest(const FString&)
{
	const FBushidoBrainSettings S;
	FBushidoBrainInput In;
	In.Distance = 300.f;
	TestTrue(TEXT("Longe: encurta"), FBushidoBrainRules::Decide(In, S).Move.X > 0.5f);

	In.Distance = 85.f; In.StrikeRoll = 0.f; In.PickRoll = 0.1f;
	const FBushidoBrainOutput Attack = FBushidoBrainRules::Decide(In, S);
	TestTrue(TEXT("No alcance com gas: ataca (jab pelo sorteio)"), Attack.bStrike && Attack.Strike == EBushidoStrikeType::Jab);

	// Perto: parte do sorteio troca pela variacao (gancho no lugar do jab, cotovelada no lugar do chute baixo).
	FBushidoBrainInput Close = In;
	Close.Distance = S.PreferredRange - 10.f; Close.PickRoll = 0.02f; // frac(0,14) < VariantChance
	TestTrue(TEXT("Perto: jab vira gancho"), FBushidoBrainRules::Decide(Close, S).Strike == EBushidoStrikeType::Hook);
	Close.PickRoll = 0.71f; // 71% cai no chute baixo; frac(4,97) = 0,97 > VariantChance
	TestTrue(TEXT("Perto, fora da chance: golpe normal"), FBushidoBrainRules::Decide(Close, S).Strike == EBushidoStrikeType::LegKick);
	Close.PickRoll = 0.72f; // frac(5,04) = 0,04 < VariantChance: chute baixo vira cotovelada
	TestTrue(TEXT("Perto: chute baixo vira cotovelada"), FBushidoBrainRules::Decide(Close, S).Strike == EBushidoStrikeType::Elbow);

	In.StrikeRoll = 0.9f;
	TestFalse(TEXT("Sorteio alto: nao ataca neste passo (taxa = agressividade)"), FBushidoBrainRules::Decide(In, S).bStrike);

	In.Stamina = 0.1f;
	const FBushidoBrainOutput Rest = FBushidoBrainRules::Decide(In, S);
	TestTrue(TEXT("Sem gas: recua de guarda alta"), Rest.Move.X < 0.f && Rest.Guard == EBushidoBrainGuard::High);

	In.Stamina = 1.f; In.bOpponentStriking = true; In.GuardRoll = 0.f;
	TestTrue(TEXT("Adversario atacando e passou no sorteio de guarda: defende"), FBushidoBrainRules::Decide(In, S).Guard == EBushidoBrainGuard::High);

	In.bOpponentStriking = false; In.bOpponentDowned = true; In.Distance = 70.f; In.PickRoll = 0.2f;
	const FBushidoBrainOutput Finish = FBushidoBrainRules::Decide(In, S);
	TestTrue(TEXT("Oponente caido: chuta (vira pisao/tiro de meta)"), Finish.bStrike && (Finish.Strike == EBushidoStrikeType::LegKick || Finish.Strike == EBushidoStrikeType::BodyKick));
	In.PickRoll = 0.9f;
	TestTrue(TEXT("Oponente caido: as vezes soca (vira soco de cima)"), FBushidoBrainRules::Decide(In, S).Strike == EBushidoStrikeType::Jab);

	In.bOpponentDowned = false; In.bAgainstRopes = true; In.Distance = 85.f; In.StrikeRoll = 0.9f;
	TestTrue(TEXT("Nas cordas: sai de lado"), FMath::Abs(FBushidoBrainRules::Decide(In, S).Move.Y) > 0.5f);
	return true;
}

namespace BushidoBrainTest
{
	UBushidoFighterBrain* AddBrain(ABushidoFighter* F, int32 Seed)
	{
		UBushidoFighterBrain* Brain = NewObject<UBushidoFighterBrain>(F);
		Brain->Settings.Seed = Seed;
		Brain->RegisterComponent();
		return Brain;
	}

	/** Luta curta com arbitro (rounds 20/10/10 s, intervalo 2 s). Retorna o arbitro. */
	UBushidoReferee* Fight(BushidoTest::FArena& Arena, float MaxSeconds)
	{
		FBushidoMatchSettings S;
		S.RoundLengths = { 20.f, 10.f, 10.f };
		S.IntervalLength = 2.f;
		S.PassivityGrace = 4.f;
		S.PassivityRise = 0.25f;
		UBushidoReferee* Ref = NewObject<UBushidoReferee>();
		Ref->Init(Arena.A, Arena.B, S, FVector::ZeroVector);
		for (float T = 0.f; T < MaxSeconds && !Ref->IsFinished(); T += UBushidoReferee::Step)
		{
			Ref->Tick(UBushidoReferee::Step);
			Arena.Tick(UBushidoReferee::Step);
		}
		return Ref;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoBrainVsDummyTest, "Bushido.AI.World.BeatsDummy", BushidoTest::Flags)
bool FBushidoBrainVsDummyTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(250.f);
	BushidoBrainTest::AddBrain(Arena.B, 7);
	UBushidoReferee* Ref = BushidoBrainTest::Fight(Arena, 60.f);
	const FBushidoFightStats& SB = Ref->GetStats(1);
	AddInfo(FString::Printf(TEXT("IA: %d golpes, dano %.0f, %d knockdowns | parado: consciencia %.0f, cartoes %d | %s (%s)"), SB.StrikesThrown, SB.DamageDealt,
		SB.Knockdowns, BushidoTest::FArena::Health(Arena.A), Ref->GetStats(0).YellowCards, Ref->GetDecision().Winner == 1 ? TEXT("IA venceu") : TEXT("parado venceu"),
		*Ref->GetDecision().Reason));
	TestTrue(TEXT("A IA atacou"), SB.StrikesThrown > 5);
	TestTrue(TEXT("A IA acertou"), SB.DamageDealt > 20.f);
	TestTrue(TEXT("Luta terminou (tempo ou nocaute)"), Ref->IsFinished());
	TestEqual(TEXT("A IA venceu"), Ref->GetDecision().Winner, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoBrainVsBrainTest, "Bushido.AI.World.AIvsAI", BushidoTest::Flags)
bool FBushidoBrainVsBrainTest::RunTest(const FString&)
{
	auto Run = [](int32 SeedA, int32 SeedB, FString& Out)
	{
		BushidoTest::FArena Arena(250.f);
		BushidoBrainTest::AddBrain(Arena.A, SeedA);
		BushidoBrainTest::AddBrain(Arena.B, SeedB);
		UBushidoReferee* Ref = BushidoBrainTest::Fight(Arena, 60.f);
		const FBushidoFightStats& SA = Ref->GetStats(0);
		const FBushidoFightStats& SB = Ref->GetStats(1);
		Out = FString::Printf(TEXT("A %d golpes/%.0f dano/%d kd | B %d golpes/%.0f dano/%d kd | vence %s (%s)"), SA.StrikesThrown, SA.DamageDealt, SA.Knockdowns,
			SB.StrikesThrown, SB.DamageDealt, SB.Knockdowns, Ref->GetDecision().Winner == 0 ? TEXT("A") : TEXT("B"), *Ref->GetDecision().Reason);
		return SA.StrikesThrown > 3 && SB.StrikesThrown > 3 && SA.DamageDealt > 0.f && SB.DamageDealt > 0.f && Ref->IsFinished();
	};
	FString First, Second;
	TestTrue(TEXT("IA x IA: os dois lutam e a luta termina"), Run(3, 11, First));
	Run(3, 11, Second);
	AddInfo(First);
	TestEqual(TEXT("Deterministico: mesma semente, mesma luta"), Second, First);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
