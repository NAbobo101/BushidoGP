#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Combat/BushidoReactionTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/BushidoGameplayTags.h"

// Reacao ao golpe por regras (ADR 0008): sentido de cada reacao nas regras e no esqueleto real.

namespace BushidoReactionTest
{
	FBushidoReaction Pick(const FGameplayTag& Region, EBushidoStrikeTrajectory T, int32 Side, bool bBlocked = false, float Damage = 9.f)
	{
		return FBushidoReactionRules::Choose(Region, T, Side, bBlocked, Damage, 0.f, FBushidoReactionSettings());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoReactionRulesTest, "Bushido.Reaction.Rules", BushidoTest::Flags)
bool FBushidoReactionRulesTest::RunTest(const FString&)
{
	using namespace BushidoReactionTest;
	using T = EBushidoStrikeTrajectory;
	const FBushidoReaction BodyStraight = Pick(BushidoTags::Damage_Region_Body, T::Straight, 0);
	TestTrue(TEXT("Soco/teep na barriga: dobra para a frente"), BodyStraight.ForwardFold > 15.f);
	TestTrue(TEXT("...e a cabeca NAO vai para tras (baixa)"), BodyStraight.HeadBack <= 0.f);
	const FBushidoReaction HeadStraight = Pick(BushidoTags::Damage_Region_Head, T::Straight, 0);
	TestTrue(TEXT("Reto no rosto: cabeca para tras e passo atras"), HeadStraight.HeadBack > 10.f && HeadStraight.KnockbackCm > 8.f);
	const FBushidoReaction HookFromRight = Pick(BushidoTags::Damage_Region_Head, T::Circular, 1);
	TestTrue(TEXT("Cruzado pela direita: rosto gira para a esquerda"), HookFromRight.HeadTurn < -10.f);
	TestTrue(TEXT("...tronco inclina para a esquerda (para longe)"), HookFromRight.SideLean > 0.f);
	TestTrue(TEXT("Cruzado pela esquerda: rosto gira para a direita"), Pick(BushidoTags::Damage_Region_Head, T::Circular, -1).HeadTurn > 10.f);
	TestTrue(TEXT("Uppercut: queixo sobe e costas arqueiam"), Pick(BushidoTags::Damage_Region_Head, T::Rising, 0).HeadBack > 15.f
		&& Pick(BushidoTags::Damage_Region_Head, T::Rising, 0).ForwardFold < 0.f);
	const FBushidoReaction RibsFromRight = Pick(BushidoTags::Damage_Region_Body, T::Circular, 1);
	TestTrue(TEXT("Chute nas costelas pela direita: dobra para a direita (sobre o impacto) e um pouco a frente"),
		RibsFromRight.SideLean < -10.f && RibsFromRight.ForwardFold > 0.f);
	TestTrue(TEXT("Joelhada: dobra para a frente com a cabeca baixa"), Pick(BushidoTags::Damage_Region_Body, T::Rising, 0).ForwardFold > 10.f);
	const FBushidoReaction Leg = Pick(BushidoTags::Damage_Region_Leg, T::Circular, -1);
	TestTrue(TEXT("Chute baixo na perna esquerda: ela balanca para tras e o joelho cede"), Leg.LegSide == -1 && Leg.LegSwing > 10.f && Leg.KneeBend > 10.f);
	const FBushidoReaction Blocked = Pick(BushidoTags::Damage_Region_Head, T::Straight, 0, true);
	TestTrue(TEXT("Na guarda: recua pouco"), Blocked.HeadBack < 6.f && Blocked.KnockbackCm < 5.f);
	TestTrue(TEXT("Golpe forte reage mais"), Pick(BushidoTags::Damage_Region_Body, T::Straight, 0, false, 18.f).ForwardFold > BodyStraight.ForwardFold);

	TestEqual(TEXT("Envelope comeca em 0"), FBushidoReactionRules::Envelope(0.f, 0.5f), 0.f);
	TestTrue(TEXT("Envelope cheio logo depois do ataque"), FBushidoReactionRules::Envelope(0.08f, 0.5f) > 0.95f);
	TestEqual(TEXT("Envelope volta a 0"), FBushidoReactionRules::Envelope(0.5f, 0.5f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoReactionWorldTest, "Bushido.Content.HitReactions", BushidoTest::Flags)
bool FBushidoReactionWorldTest::RunTest(const FString&)
{
	using namespace BushidoReactionTest;
	using T = EBushidoStrikeTrajectory;
	UBushidoFighterData* Data = LoadObject<UBushidoFighterData>(nullptr, TEXT("/Game/Bushido/Data/DA_Fighter_Opponent.DA_Fighter_Opponent"));
	if (!TestNotNull(TEXT("DataAsset"), Data))
	{
		return false;
	}
	// Mede ossos no espaco do componente do Manny (frente +Y, esquerda +X, cima +Z) no pico da reacao.
	struct FCase { const TCHAR* Name; FBushidoReaction R; const TCHAR* Bone; FVector Expect; };
	const FCase Cases[] = {
		{ TEXT("barriga: cabeca vai para a frente e desce"), Pick(BushidoTags::Damage_Region_Body, T::Straight, 0), TEXT("head"), FVector(0, 1, -1) },
		{ TEXT("reto no rosto: cabeca vai para tras"), Pick(BushidoTags::Damage_Region_Head, T::Straight, 0), TEXT("head"), FVector(0, -1, 0) },
		{ TEXT("cruzado pela direita: cabeca vai para a esquerda"), Pick(BushidoTags::Damage_Region_Head, T::Circular, 1), TEXT("head"), FVector(1, 0, 0) },
		{ TEXT("costelas pela direita: tronco vai para a direita"), Pick(BushidoTags::Damage_Region_Body, T::Circular, 1), TEXT("head"), FVector(-1, 0, 0) },
		{ TEXT("chute baixo na direita: pe direito vai para tras"), Pick(BushidoTags::Damage_Region_Leg, T::Circular, 1), TEXT("foot_r"), FVector(0, -1, 0) },
	};
	for (const FCase& Case : Cases)
	{
		BushidoTest::FArena Arena(300.f, Data, Data);
		Arena.Tick(0.3f);
		USkeletalMeshComponent* Mesh = Arena.B->GetMesh();
		auto Where = [Mesh, &Case]() { return Mesh->GetSocketTransform(Case.Bone, RTS_Component).GetLocation(); };
		const FVector Before = Where();
		Arena.B->StartHitReaction(Case.R, FVector::ZeroVector);
		Arena.Tick(0.09f);
		const FVector Delta = Where() - Before;
		const float Along = FVector::DotProduct(Delta, Case.Expect.GetSafeNormal());
		AddInfo(FString::Printf(TEXT("%s: deslocou (%.1f, %.1f, %.1f) cm; na direcao esperada %.1f cm"), Case.Name, Delta.X, Delta.Y, Delta.Z, Along));
		TestTrue(FString::Printf(TEXT("%s (> 3 cm na direcao certa)"), Case.Name), Along > 3.f);
		Arena.Tick(Case.R.Duration + 0.2f);
		const float Back = (Where() - Before).Size();
		TestTrue(FString::Printf(TEXT("%s: voltou a pose (%.1f cm)"), Case.Name, Back), Back < 5.f); // a guarda parada oscila uns cm
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
