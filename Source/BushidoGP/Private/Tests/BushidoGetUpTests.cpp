#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "BushidoTestArena.h"
#include "Combat/BushidoGetUpTypes.h"
#include "Core/BushidoGameplayTags.h"

// Levantar por regras: fases deterministicas, modificadores e vulnerabilidade.

namespace BushidoGetUpTest
{
	FBushidoGetUpPlan Plan(float Groggy, float LegL = 0.f, float LegR = 0.f, float Stamina = 1.f,
		EBushidoBodyOrientation O = EBushidoBodyOrientation::FaceUp, float Ropes = 1000.f)
	{
		FBushidoGetUpInput In;
		In.Orientation = O; In.Groggy = Groggy; In.LegLeft = LegL; In.LegRight = LegR; In.Stamina = Stamina; In.DistanceToRopes = Ropes;
		return FBushidoGetUpRules::Plan(In, FBushidoGetUpSettings());
	}

	/** Avanca o mundo ate a condicao (no maximo Limit s). Retorna o tempo gasto. */
	template <typename TPred>
	float TickUntil(const BushidoTest::FArena& Arena, TPred Pred, float Limit = 15.f)
	{
		float T = 0.f;
		while (T < Limit && !Pred())
		{
			Arena.Tick(1.f / 60.f);
			T += 1.f / 60.f;
		}
		return T;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGetUpStyleTest, "Bushido.GetUp.Rules.Style", BushidoTest::Flags)
bool FBushidoGetUpStyleTest::RunTest(const FString&)
{
	using namespace BushidoGetUpTest;
	using O = EBushidoBodyOrientation;
	TestTrue(TEXT("De costas: technical stand-up"), Plan(0.2f).Style == EBushidoGetUpStyle::TechnicalStandUp);
	TestTrue(TEXT("De brucos: quatro apoios"), Plan(0.2f, 0.f, 0.f, 1.f, O::FaceDown).Style == EBushidoGetUpStyle::Turtle);
	TestTrue(TEXT("Grogue perto das cordas: usa as cordas"), Plan(0.6f, 0.f, 0.f, 1.f, O::FaceUp, 60.f).Style == EBushidoGetUpStyle::Ropes);
	TestTrue(TEXT("Grogue longe das cordas: nao usa"), Plan(0.6f, 0.f, 0.f, 1.f, O::FaceUp, 250.f).Style != EBushidoGetUpStyle::Ropes);
	TestTrue(TEXT("Inteiro perto das cordas: nao precisa delas"), Plan(0.1f, 0.f, 0.f, 1.f, O::FaceUp, 60.f).Style != EBushidoGetUpStyle::Ropes);
	TestEqual(TEXT("Perna esquerda machucada: apoia na direita"), Plan(0.f, 0.5f, 0.f).SupportSide, 1);
	TestEqual(TEXT("Perna direita machucada: apoia na esquerda"), Plan(0.f, 0.f, 0.5f).SupportSide, -1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGetUpTimingTest, "Bushido.GetUp.Rules.Timing", BushidoTest::Flags)
bool FBushidoGetUpTimingTest::RunTest(const FString&)
{
	using namespace BushidoGetUpTest;
	const float Fresh = Plan(0.f).TotalTime();
	TestTrue(TEXT("Grogue demora mais"), Plan(0.7f).TotalTime() > Fresh * 1.4f);
	TestTrue(TEXT("Perna machucada demora mais"), Plan(0.f, 0.8f).TotalTime() > Fresh);
	TestTrue(TEXT("Sem gas demora mais"), Plan(0.f, 0.f, 0.f, 0.f).TotalTime() > Fresh);
	TestTrue(TEXT("Grogue fica mais tempo no chao"), Plan(0.7f).TimeOnGround() > Plan(0.f).TimeOnGround());

	const FBushidoGetUpPlan Out = Plan(0.9f);
	int32 Bases = 0;
	for (const FBushidoGetUpStep& S : Out.Steps) { Bases += S.Phase == EBushidoGetUpPhase::Base ? 1 : 0; }
	TestTrue(TEXT("Muito grogue tropeca e volta para a base"), Out.bStumbles && Bases == 2);
	TestFalse(TEXT("Inteiro nao tropeca"), Plan(0.3f).bStumbles);

	const FBushidoGetUpPlan A = Plan(0.42f, 0.1f, 0.3f, 0.6f), B = Plan(0.42f, 0.1f, 0.3f, 0.6f);
	bool bSame = A.Steps.Num() == B.Steps.Num() && A.Style == B.Style;
	for (int32 i = 0; bSame && i < A.Steps.Num(); ++i) { bSame = A.Steps[i].Phase == B.Steps[i].Phase && A.Steps[i].Duration == B.Steps[i].Duration; }
	TestTrue(TEXT("Deterministico: mesmo estado, mesmo plano"), bSame);

	TestTrue(TEXT("Virando e na base conta como caido"), FBushidoGetUpRules::CountsAsDowned(EBushidoGetUpPhase::Turning) && FBushidoGetUpRules::CountsAsDowned(EBushidoGetUpPhase::Base));
	TestFalse(TEXT("Subindo ja nao conta como caido"), FBushidoGetUpRules::CountsAsDowned(EBushidoGetUpPhase::Rising));
	TestTrue(TEXT("Sentado na base pode dar pedalada"), FBushidoGetUpRules::CanUpkick(EBushidoGetUpPhase::Base, EBushidoGetUpStyle::TechnicalStandUp));
	TestFalse(TEXT("De quatro apoios nao da pedalada"), FBushidoGetUpRules::CanUpkick(EBushidoGetUpPhase::Base, EBushidoGetUpStyle::Turtle));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGetUpGroggyWorldTest, "Bushido.GetUp.World.GroggyTakesLonger", BushidoTest::Flags)
bool FBushidoGetUpGroggyWorldTest::RunTest(const FString&)
{
	using namespace BushidoGetUpTest;
	auto TimeToStand = [this](float HeadDamage)
	{
		BushidoTest::FArena Arena(400.f);
		Arena.B->GetAbilitySystemComponent()->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHeadDamageAttribute(), HeadDamage);
		Arena.B->EnterDowned();
		return TickUntil(Arena, [&Arena]() { return !Arena.B->IsDowned() && Arena.B->GetGetUpPhase() == EBushidoGetUpPhase::None; });
	};
	const float Fresh = TimeToStand(5.f);
	const float Groggy = TimeToStand(80.f);
	AddInfo(FString::Printf(TEXT("ate ficar firme: inteiro %.2f s, grogue %.2f s"), Fresh, Groggy));
	TestTrue(TEXT("Grogue leva mais tempo para ficar firme"), Groggy > Fresh + 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoGetUpVulnerableTest, "Bushido.GetUp.World.VulnerableUntilRising", BushidoTest::Flags)
bool FBushidoGetUpVulnerableTest::RunTest(const FString&)
{
	using namespace BushidoGetUpTest;
	BushidoTest::FArena Arena;
	FBushidoDamageProfile P; P.Body = 30.f; // cai para a frente -> de brucos -> quatro apoios
	Arena.B->EnterDownedWithProfile(P);
	TickUntil(Arena, [&Arena]() { return Arena.B->GetGetUpPhase() == EBushidoGetUpPhase::Base; });
	TestTrue(TEXT("Na base de quatro apoios"), Arena.B->GetAbilitySystemComponent()->HasMatchingGameplayTag(BushidoTags::State_TurtlePosition));
	TestTrue(TEXT("Ainda conta como caido"), Arena.B->IsDowned());
	TestFalse(TEXT("De quatro apoios nao da pedalada"), Arena.B->TryStrike(EBushidoStrikeType::Upkick));
	// O atacante se posiciona como o jogador faria: a um passo do corpo ajoelhado.
	const FVector Body = Arena.B->GetBodyLocation();
	Arena.A->SetActorLocationAndRotation(FVector(Body.X - 90.f, Body.Y, Arena.A->GetActorLocation().Z), FRotator::ZeroRotator);
	const float Before = BushidoTest::FArena::Health(Arena.B);
	TestTrue(TEXT("Tiro de meta liberado em quem esta de quatro"), Arena.A->TryStrike(EBushidoStrikeType::SoccerKick));
	Arena.Tick(0.5f);
	TestTrue(TEXT("Tiro de meta acertou quem estava de quatro"), BushidoTest::FArena::Health(Arena.B) < Before);

	BushidoTest::FArena Arena2;
	Arena2.B->EnterDowned();
	TickUntil(Arena2, [&Arena2]() { return Arena2.B->GetGetUpPhase() == EBushidoGetUpPhase::Rising; });
	TestFalse(TEXT("Subindo: nao conta mais como caido"), Arena2.B->IsDowned());
	TestFalse(TEXT("Subindo: tiro de meta nao vale"), Arena2.A->TryStrike(EBushidoStrikeType::SoccerKick));
	TestFalse(TEXT("Subindo: nao golpeia"), Arena2.B->TryStrike(EBushidoStrikeType::Jab));
	TickUntil(Arena2, [&Arena2]() { return Arena2.B->GetGetUpPhase() == EBushidoGetUpPhase::Unsteady; });
	TestTrue(TEXT("Instavel: ja golpeia"), Arena2.B->TryStrike(EBushidoStrikeType::Jab));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
