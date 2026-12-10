#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"

// ---------------------------------------------------------------- regras puras

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRulesGuardTest, "Bushido.Combat.Rules.Guard", BushidoTest::Flags)
bool FBushidoRulesGuardTest::RunTest(const FString&)
{
	using namespace BushidoTest;
	const FGameplayTagContainer None;
	const FGameplayTagContainer High(BushidoTags::State_Guard_High);
	const FGameplayTagContainer Low(BushidoTags::State_Guard_Low);
	FGameplayTagContainer HighDowned(BushidoTags::State_Guard_High);
	HighDowned.AddTag(BushidoTags::State_Ground_Downed);

	TestEqual(TEXT("Sem guarda: dano cheio"), FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Head, 10.f), None).Damage, 10.f);

	const FBushidoHitOutcome HeadVsHigh = FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Head, 10.f), High);
	TestTrue(TEXT("Guarda alta bloqueia cabeca"), HeadVsHigh.bBlocked);
	TestEqual(TEXT("Bloqueio deixa passar 20%"), HeadVsHigh.Damage, 2.f);
	TestEqual(TEXT("Bloqueio custa 50% em stamina ao defensor"), HeadVsHigh.DefenderStaminaDrain, 5.f);

	TestFalse(TEXT("Guarda alta nao protege o corpo"), FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Body, 10.f), High).bBlocked);
	TestTrue(TEXT("Guarda baixa protege o corpo"), FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Body, 10.f), Low).bBlocked);
	TestFalse(TEXT("Chute na perna nao e bloqueavel"), FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Leg, 10.f), Low).bBlocked);
	TestFalse(TEXT("Caido nao bloqueia"), FBushidoCombatRules::ResolveHit(Strike(BushidoTags::Damage_Region_Head, 10.f), HighDowned).bBlocked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRulesTargetStateTest, "Bushido.Combat.Rules.TargetState", BushidoTest::Flags)
bool FBushidoRulesTargetStateTest::RunTest(const FString&)
{
	FBushidoStrikeSpec Standing;
	FBushidoStrikeSpec Ground;
	Ground.bTargetMustBeDowned = true;
	TestTrue(TEXT("Golpe em pe acerta quem esta em pe"), FBushidoCombatRules::CanHitTarget(Standing, false));
	TestFalse(TEXT("Golpe em pe passa por cima de quem esta caido"), FBushidoCombatRules::CanHitTarget(Standing, true));
	TestTrue(TEXT("Golpe de chao acerta o caido"), FBushidoCombatRules::CanHitTarget(Ground, true));
	TestFalse(TEXT("Golpe de chao nao vale em pe"), FBushidoCombatRules::CanHitTarget(Ground, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRulesCapsuleTest, "Bushido.Combat.Rules.Capsule", BushidoTest::Flags)
bool FBushidoRulesCapsuleTest::RunTest(const FString&)
{
	const FVector Center(100.f, 0.f, 200.f);
	TestTrue(TEXT("Toca a lateral"), FBushidoCombatRules::SphereTouchesCapsule(FVector(55.f, 0.f, 200.f), 10.f, Center, 38.f, 92.f));
	TestFalse(TEXT("Longe demais"), FBushidoCombatRules::SphereTouchesCapsule(FVector(30.f, 0.f, 200.f), 10.f, Center, 38.f, 92.f));
	TestTrue(TEXT("Acima do centro, dentro da semiesfera"), FBushidoCombatRules::SphereTouchesCapsule(FVector(100.f, 0.f, 300.f), 10.f, Center, 38.f, 92.f));
	TestFalse(TEXT("Acima da capsula"), FBushidoCombatRules::SphereTouchesCapsule(FVector(100.f, 0.f, 360.f), 10.f, Center, 38.f, 92.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoAnimDirectionTest, "Bushido.Animation.Direction", BushidoTest::Flags)
bool FBushidoAnimDirectionTest::RunTest(const FString&)
{
	const FRotator FacingX(0.f, 0.f, 0.f);
	TestEqual(TEXT("Frente = 0"), UBushidoFighterAnimInstance::ComputeDirection(FVector(100.f, 0.f, 0.f), FacingX), 0.f);
	TestEqual(TEXT("Direita = 90"), UBushidoFighterAnimInstance::ComputeDirection(FVector(0.f, 100.f, 0.f), FacingX), 90.f);
	TestEqual(TEXT("Esquerda = -90"), UBushidoFighterAnimInstance::ComputeDirection(FVector(0.f, -100.f, 0.f), FacingX), -90.f);
	TestEqual(TEXT("Parado = 0"), UBushidoFighterAnimInstance::ComputeDirection(FVector::ZeroVector, FacingX), 0.f);
	TestEqual(TEXT("Relativo ao ator"), UBushidoFighterAnimInstance::ComputeDirection(FVector(0.f, 100.f, 0.f), FRotator(0.f, 90.f, 0.f)), 0.f);
	return true;
}

// ---------------------------------------------------------------- luta simulada

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldJabTest, "Bushido.Combat.World.JabHits", BushidoTest::Flags)
bool FBushidoWorldJabTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	TestTrue(TEXT("Jab ativa"), Arena.A->TryStrike(EBushidoStrikeType::Jab));
	Arena.Tick(0.6f);
	TestEqual(TEXT("Jab tira 5 de consciencia"), BushidoTest::FArena::Health(Arena.B), 95.f);
	TestEqual(TEXT("Dano registrado na cabeca"), Arena.B->GetVitals()->GetHeadDamage(), 5.f);
	TestEqual(TEXT("Atacante gastou 8 de stamina"), BushidoTest::FArena::Stamina(Arena.A), 92.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldOutOfRangeTest, "Bushido.Combat.World.OutOfRange", BushidoTest::Flags)
bool FBushidoWorldOutOfRangeTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(400.f);
	Arena.A->TryStrike(EBushidoStrikeType::Jab);
	Arena.Tick(0.6f);
	TestEqual(TEXT("Longe demais: nada acontece"), BushidoTest::FArena::Health(Arena.B), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldGuardTest, "Bushido.Combat.World.GuardBlocks", BushidoTest::Flags)
bool FBushidoWorldGuardTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	Arena.B->GetAbilitySystemComponent()->AddLooseGameplayTag(BushidoTags::State_Guard_High);
	Arena.A->TryStrike(EBushidoStrikeType::Jab);
	Arena.Tick(0.6f);
	TestEqual(TEXT("Guarda alta: passa 20% do jab"), BushidoTest::FArena::Health(Arena.B), 99.f);
	TestEqual(TEXT("Defensor perde 2,5 de stamina"), BushidoTest::FArena::Stamina(Arena.B), 97.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldGroundGameTest, "Bushido.Combat.World.KnockdownSoccerKickStomp", BushidoTest::Flags)
bool FBushidoWorldGroundGameTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	TestFalse(TEXT("Tiro de meta exige oponente caido"), Arena.A->TryStrike(EBushidoStrikeType::SoccerKick));

	BushidoTest::FArena::SetHealth(Arena.B, 3.f);
	Arena.A->TryStrike(EBushidoStrikeType::Jab);
	Arena.Tick(0.6f);
	TestTrue(TEXT("Consciencia zerada derruba"), Arena.B->IsDowned());
	TestEqual(TEXT("Caido fica com 20% de reserva"), BushidoTest::FArena::Health(Arena.B), 20.f);

	TestTrue(TEXT("Tiro de meta liberado com oponente caido"), Arena.A->TryStrike(EBushidoStrikeType::SoccerKick));
	Arena.Tick(1.0f);
	TestEqual(TEXT("Tiro de meta tira 18"), BushidoTest::FArena::Health(Arena.B), 2.f);

	TestTrue(TEXT("Pisao liberado"), Arena.A->TryStrike(EBushidoStrikeType::Stomp));
	Arena.Tick(1.0f);
	TestTrue(TEXT("Reserva zerada no chao = nocaute"), Arena.B->IsKnockedOut());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldNoStandingHitOnDownedTest, "Bushido.Combat.World.StandingStrikeMissesDowned", BushidoTest::Flags)
bool FBushidoWorldNoStandingHitOnDownedTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	Arena.B->EnterDowned();
	Arena.A->TryStrike(EBushidoStrikeType::Jab);
	Arena.Tick(0.6f);
	TestEqual(TEXT("Jab em pe nao acerta o caido"), BushidoTest::FArena::Health(Arena.B), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldUpkickTest, "Bushido.Combat.World.UpkickWhileDowned", BushidoTest::Flags)
bool FBushidoWorldUpkickTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	TestFalse(TEXT("Pedalada so caido"), Arena.A->TryStrike(EBushidoStrikeType::Upkick));
	Arena.A->EnterDowned();
	TestFalse(TEXT("Caido nao da jab"), Arena.A->TryStrike(EBushidoStrikeType::Jab));
	TestTrue(TEXT("Caido pode dar pedalada"), Arena.A->TryStrike(EBushidoStrikeType::Upkick));
	Arena.Tick(0.6f);
	TestEqual(TEXT("Pedalada tira 8"), BushidoTest::FArena::Health(Arena.B), 92.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoWorldGetUpTest, "Bushido.Combat.World.GetUp", BushidoTest::Flags)
bool FBushidoWorldGetUpTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	Arena.A->GetAbilitySystemComponent()->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), 50.f);
	Arena.B->EnterDowned();
	const double T0 = Arena.World->GetTimeSeconds();
	Arena.Tick(4.2f);
	AddInfo(FString::Printf(TEXT("tempo do mundo avancou %.2f s; stamina de A %.1f"), Arena.World->GetTimeSeconds() - T0, BushidoTest::FArena::Stamina(Arena.A)));
	TestTrue(TEXT("Timers rodam (stamina recuperou)"), BushidoTest::FArena::Stamina(Arena.A) > 50.f);
	TestTrue(TEXT("Depois de 4 s comeca a levantar"), Arena.B->GetGetUpPhase() != EBushidoGetUpPhase::None);
	Arena.Tick(Arena.B->GetGetUpPlan().TimeOnGround());
	TestFalse(TEXT("Saiu do chao no tempo do plano"), Arena.B->IsDowned());
	TestEqual(TEXT("Volta com 35% de consciencia"), BushidoTest::FArena::Health(Arena.B), 35.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
