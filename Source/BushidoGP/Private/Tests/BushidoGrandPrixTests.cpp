#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Fighters/BushidoFighterBrain.h"
#include "Referee/BushidoReferee.h"
#include "Tournament/BushidoGrandPrix.h"

// Grand Prix numa noite: chave de 8, dano persistente, desistencia e luta reserva.

namespace BushidoGPTest
{
	TArray<FString> Names(int32 N)
	{
		TArray<FString> Out;
		for (int32 i = 0; i < N; ++i) { Out.Add(FString::Printf(TEXT("L%d"), i)); }
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGPBracketTest, "Bushido.GrandPrix.Rules.Bracket", BushidoTest::Flags)
bool FBushidoGPBracketTest::RunTest(const FString&)
{
	FBushidoGrandPrix GP;
	GP.Start(BushidoGPTest::Names(8), FBushidoGPSettings());
	int32 Fought = 0;
	for (int32 B = GP.NextBout(); B != INDEX_NONE && Fought < 20; B = GP.NextBout(), ++Fought)
	{
		GP.Report(B, 0, TEXT("decisao"), FBushidoBoutDamage(), FBushidoBoutDamage()); // lado A sempre vence
	}
	TestEqual(TEXT("8 lutadores: 7 lutas (4 + 2 + 1)"), Fought, 7);
	TestEqual(TEXT("Campeao: L0 (venceu 3)"), GP.Champion(), 0);
	TestEqual(TEXT("Campeao com 3 vitorias"), GP.GetFighters()[0].Wins, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGPDamageTest, "Bushido.GrandPrix.Rules.PersistentDamage", BushidoTest::Flags)
bool FBushidoGPDamageTest::RunTest(const FString&)
{
	FBushidoGPSettings S;
	FBushidoGrandPrix GP;
	GP.Start(BushidoGPTest::Names(8), S);
	FBushidoBoutDamage Hurt; Hurt.Head = 50.f; Hurt.LegLeft = 20.f;
	GP.Report(0, 0, TEXT("decisao"), Hurt, FBushidoBoutDamage());
	TestEqual(TEXT("Cabeca: 50 menos 30% no vestiario"), GP.GetFighters()[0].HeadDamage, 35.f, 0.01f);
	TestEqual(TEXT("Perna esquerda carregada"), GP.GetFighters()[0].LegLeft, 14.f, 0.01f);
	TestTrue(TEXT("Perdedor eliminado"), GP.GetFighters()[1].bEliminated);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGPReserveTest, "Bushido.GrandPrix.Rules.ReserveReplacesWithdrawn", BushidoTest::Flags)
bool FBushidoGPReserveTest::RunTest(const FString&)
{
	FBushidoGrandPrix GP;
	GP.Start(BushidoGPTest::Names(10), FBushidoGPSettings()); // 8 + 2 reservas
	FBushidoBoutDamage Wrecked; Wrecked.Head = 250.f; // vence, mas destruido
	GP.Report(GP.NextBout(), 0, TEXT("nocaute"), Wrecked, FBushidoBoutDamage()); // L0 vence muito machucado
	for (int32 B = GP.NextBout(); B != INDEX_NONE; B = GP.NextBout())
	{
		const FBushidoGPBout& Bout = GP.GetBouts()[B];
		if (Bout.Round == 1)
		{
			TestTrue(TEXT("Semis montadas so depois da luta reserva"), GP.GetBouts()[4].Winner != INDEX_NONE);
			break;
		}
		GP.Report(B, 0, TEXT("decisao"), FBushidoBoutDamage(), FBushidoBoutDamage());
	}
	const FBushidoGPBout* Semi = GP.GetBouts().FindByPredicate([](const FBushidoGPBout& B) { return B.Round == 1; });
	if (!TestNotNull(TEXT("Semifinal existe"), Semi))
	{
		return false;
	}
	TestTrue(TEXT("L0 saiu pelo medico"), GP.GetFighters()[0].bWithdrawn);
	TestEqual(TEXT("O vencedor da luta reserva (L8) entra no lugar"), Semi->A, 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGPSimTest, "Bushido.GrandPrix.World.NightOfAI", BushidoTest::Flags)
bool FBushidoGPSimTest::RunTest(const FString&)
{
	// A noite inteira com lutas de IA de verdade (rounds curtos), carregando o dano entre lutas.
	FBushidoGrandPrix GP;
	GP.Start(BushidoGPTest::Names(8), FBushidoGPSettings());
	FBushidoMatchSettings M;
	M.RoundLengths = { 12.f, 6.f };
	M.IntervalLength = 1.f;
	TArray<FString> Log;
	for (int32 B = GP.NextBout(); B != INDEX_NONE; B = GP.NextBout())
	{
		const FBushidoGPBout Bout = GP.GetBouts()[B];
		const FBushidoGPFighter FA = GP.GetFighters()[Bout.A];
		const FBushidoGPFighter FB = GP.GetFighters()[Bout.B];
		BushidoTest::FArena Arena(200.f);
		Arena.A->ApplyPersistentDamage(FA.HeadDamage, FA.BodyDamage, FA.LegLeft, FA.LegRight);
		Arena.B->ApplyPersistentDamage(FB.HeadDamage, FB.BodyDamage, FB.LegLeft, FB.LegRight);
		for (ABushidoFighter* F : { Arena.A, Arena.B })
		{
			UBushidoFighterBrain* Brain = NewObject<UBushidoFighterBrain>(F);
			Brain->Settings.Seed = 100 + B * 2 + (F == Arena.B ? 1 : 0);
			Brain->RegisterComponent();
		}
		UBushidoReferee* Ref = NewObject<UBushidoReferee>();
		Ref->Init(Arena.A, Arena.B, M, FVector::ZeroVector);
		for (float T = 0.f; T < 40.f && !Ref->IsFinished(); T += UBushidoReferee::Step)
		{
			Ref->Tick(UBushidoReferee::Step);
			Arena.Tick(UBushidoReferee::Step);
		}
		auto Taken = [](const ABushidoFighter* F, const FBushidoGPFighter& Before)
		{
			FBushidoBoutDamage D;
			D.Head = F->GetVitals()->GetHeadDamage() - Before.HeadDamage;
			D.Body = F->GetVitals()->GetBodyDamage() - Before.BodyDamage;
			return D;
		};
		GP.Report(B, Ref->GetDecision().Winner, Ref->GetDecision().Reason, Taken(Arena.A, FA), Taken(Arena.B, FB));
		Log.Add(FString::Printf(TEXT("%s x %s -> %s (%s)"), *FA.Name, *FB.Name, *GP.GetFighters()[GP.GetBouts()[B].Winner].Name, *Ref->GetDecision().Reason));
	}
	for (const FString& L : Log) { AddInfo(L); }
	const int32 Champ = GP.Champion();
	if (!TestTrue(TEXT("A noite tem campeao"), Champ != INDEX_NONE))
	{
		return false;
	}
	const FBushidoGPFighter& C = GP.GetFighters()[Champ];
	AddInfo(FString::Printf(TEXT("CAMPEAO: %s (%d vitorias, sai com cabeca %.0f / corpo %.0f)"), *C.Name, C.Wins, C.HeadDamage, C.BodyDamage));
	TestEqual(TEXT("7 lutas"), Log.Num(), 7);
	TestEqual(TEXT("Campeao venceu 3"), C.Wins, 3);
	TestTrue(TEXT("Campeao carrega dano da noite"), C.HeadDamage + C.BodyDamage > 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
