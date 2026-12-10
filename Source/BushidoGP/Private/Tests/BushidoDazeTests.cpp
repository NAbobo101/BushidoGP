#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Combat/BushidoDazeTypes.h"
#include "GameFramework/CharacterMovementComponent.h"

// Atordoamento (queixo): sobe com golpes na cabeca, clareia em pe, em 1 as pernas cedem.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoDazeRulesTest, "Bushido.Daze.Rules", BushidoTest::Flags)
bool FBushidoDazeRulesTest::RunTest(const FString&)
{
	const FBushidoDazeSettings S;
	TestEqual(TEXT("Jab (5) num queixo medio: +0,11"), FBushidoDazeRules::AfterHeadHit(0.f, 5.f, S), 5.f / 45.f, 0.001f);
	TestEqual(TEXT("Nunca passa de 1"), FBushidoDazeRules::AfterHeadHit(0.95f, 50.f, S), 1.f);
	FBushidoDazeSettings Iron = S; Iron.DazePerHeadDamage = 1.f / 90.f;
	TestTrue(TEXT("Queixo de ferro atordoa menos"), FBushidoDazeRules::AfterHeadHit(0.f, 9.f, Iron) < FBushidoDazeRules::AfterHeadHit(0.f, 9.f, S));

	TestEqual(TEXT("Logo depois do golpe nao clareia"), FBushidoDazeRules::Recover(0.6f, 1.f, 0.5f, S), 0.6f);
	TestEqual(TEXT("Depois do atraso clareia"), FBushidoDazeRules::Recover(0.6f, 1.f, 3.f, S), 0.52f, 0.001f);
	TestEqual(TEXT("Nao fica negativo"), FBushidoDazeRules::Recover(0.01f, 5.f, 10.f, S), 0.f);

	TestEqual(TEXT("Abaixo do limiar as pernas estao firmes"), FBushidoDazeRules::Wobble(0.3f, S), 0.f);
	TestTrue(TEXT("Acima do limiar comecam a falhar"), FBushidoDazeRules::Wobble(0.6f, S) > 0.f);
	TestEqual(TEXT("Velocidade cheia sem atordoamento"), FBushidoDazeRules::MoveSpeedMultiplier(0.f, S), 1.f);
	TestEqual(TEXT("Velocidade minima no maximo"), FBushidoDazeRules::MoveSpeedMultiplier(1.f, S), S.MinMoveSpeed, 0.001f);
	TestTrue(TEXT("Grogue golpeia mais devagar"), FBushidoDazeRules::StrikeTimeMultiplier(0.9f, S) > 1.2f);
	TestTrue(TEXT("Pernas cedem em 1"), FBushidoDazeRules::LegsGiveOut(1.f) && !FBushidoDazeRules::LegsGiveOut(0.99f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoDazeLegsGiveOutTest, "Bushido.Daze.World.LegsGiveOut", BushidoTest::Flags)
bool FBushidoDazeLegsGiveOutTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	int32 Jabs = 0;
	while (!Arena.B->IsDowned() && Jabs < 15)
	{
		Arena.A->TryStrike(EBushidoStrikeType::Jab);
		Arena.Tick(0.6f);
		++Jabs;
	}
	AddInfo(FString::Printf(TEXT("caiu depois de %d jabs; consciencia %.0f; atordoamento %.2f"), Jabs, BushidoTest::FArena::Health(Arena.B), Arena.B->GetDaze()));
	TestTrue(TEXT("As pernas cederam"), Arena.B->IsDowned());
	TestTrue(TEXT("Caiu com consciencia sobrando (nao foi a consciencia que zerou)"), BushidoTest::FArena::Health(Arena.B) > 40.f);
	TestTrue(TEXT("Queda de quem apaga: desaba"), Arena.B->GetFallPlan().Kind == EBushidoFallKind::Collapse);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoDazeWorldEffectsTest, "Bushido.Daze.World.SlowAndRecover", BushidoTest::Flags)
bool FBushidoDazeWorldEffectsTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	const float FreshSpeed = Arena.B->GetCharacterMovement()->MaxWalkSpeed;
	Arena.B->SetDaze(0.8f);
	TestTrue(TEXT("Grogue anda mais devagar"), Arena.B->GetCharacterMovement()->MaxWalkSpeed < FreshSpeed * 0.85f);
	TestTrue(TEXT("Grogue golpeia mais devagar"), Arena.B->GetStrikeTimeMultiplier() > 1.15f);
	Arena.Tick(1.5f);
	TestEqual(TEXT("Antes do atraso nao clareia"), Arena.B->GetDaze(), 0.8f, 0.001f);
	Arena.Tick(5.f);
	AddInfo(FString::Printf(TEXT("atordoamento depois de 6,5 s: %.2f"), Arena.B->GetDaze()));
	TestTrue(TEXT("Clareou em pe"), Arena.B->GetDaze() < 0.5f);
	TestTrue(TEXT("Velocidade voltando"), Arena.B->GetCharacterMovement()->MaxWalkSpeed > FreshSpeed * 0.85f);

	// No chao nao clareia: o levantar usa o atordoamento da queda.
	BushidoTest::FArena Arena2;
	Arena2.B->SetDaze(0.9f);
	Arena2.B->EnterDowned();
	Arena2.Tick(3.9f);
	TestEqual(TEXT("Caido nao clareia"), Arena2.B->GetDaze(), 0.9f, 0.001f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
