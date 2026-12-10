#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Combat/BushidoFallTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

// Queda guiada pelo dano (ADR 0003): regras puras, corpo de referencia e a fisica de verdade.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallPlanTest, "Bushido.Fall.Rules.Plan", BushidoTest::Flags)
bool FBushidoFallPlanTest::RunTest(const FString&)
{
	auto Plan = [](float Head, float Body, float L, float R, FVector2D Push = FVector2D(-1.f, 0.f))
	{
		FBushidoDamageProfile P; P.Head = Head; P.Body = Body; P.LegLeft = L; P.LegRight = R; P.LastHitPush = Push;
		return FBushidoFallRules::Plan(P);
	};
	const FBushidoFallPlan Head = Plan(40.f, 5.f, 0.f, 0.f);
	TestTrue(TEXT("Cabeca: desaba"), Head.Kind == EBushidoFallKind::Collapse);
	TestTrue(TEXT("Cabeca com golpe de frente: cai para tras"), Head.LocalDirection.X < -0.8f);
	TestTrue(TEXT("Cabeca com golpe vindo da esquerda: cai para a direita"), Plan(40.f, 0.f, 0.f, 0.f, FVector2D(0.f, 1.f)).LocalDirection.Y > 0.8f);

	const FBushidoFallPlan Body = Plan(5.f, 40.f, 0.f, 0.f);
	TestTrue(TEXT("Barriga: dobra para a frente"), Body.Kind == EBushidoFallKind::Forward && Body.LocalDirection.X > 0.8f);

	const FBushidoFallPlan Left = Plan(5.f, 0.f, 40.f, 0.f);
	TestTrue(TEXT("Perna esquerda: tomba para a esquerda"), Left.Kind == EBushidoFallKind::Left && Left.LocalDirection.Y < -0.8f);
	const FBushidoFallPlan Right = Plan(5.f, 0.f, 0.f, 40.f);
	TestTrue(TEXT("Perna direita: tomba para a direita"), Right.Kind == EBushidoFallKind::Right && Right.LocalDirection.Y > 0.8f);

	const FBushidoFallPlan Mixed = Plan(0.f, 30.f, 30.f, 0.f);
	TestTrue(TEXT("Barriga + perna esquerda: frente-esquerda"), Mixed.LocalDirection.X > 0.5f && Mixed.LocalDirection.Y < -0.5f);
	TestTrue(TEXT("Sem dano: para tras"), Plan(0.f, 0.f, 0.f, 0.f).LocalDirection.X < -0.9f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallMusclesTest, "Bushido.Fall.Rules.MuscleOrder", BushidoTest::Flags)
bool FBushidoFallMusclesTest::RunTest(const FString&)
{
	using G = EBushidoLimbGroup;
	auto S = [](EBushidoFallKind K, G Group, float T) { return FBushidoFallRules::LimbStrength(K, Group, T, 0.7f); };
	TestEqual(TEXT("Tudo forte no inicio"), S(EBushidoFallKind::Forward, G::Spine, 0.f), 1.f);
	TestTrue(TEXT("Cabeca: pernas cedem antes da coluna"), S(EBushidoFallKind::Collapse, G::LegLeft, 0.2f) < S(EBushidoFallKind::Collapse, G::Spine, 0.2f));
	TestTrue(TEXT("Barriga: coluna cede antes das pernas"), S(EBushidoFallKind::Forward, G::Spine, 0.2f) < S(EBushidoFallKind::Forward, G::LegRight, 0.2f));
	TestTrue(TEXT("Perna esquerda: ela cede antes da direita"), S(EBushidoFallKind::Left, G::LegLeft, 0.2f) < S(EBushidoFallKind::Left, G::LegRight, 0.2f));
	TestTrue(TEXT("Perna direita: ela cede antes da esquerda"), S(EBushidoFallKind::Right, G::LegRight, 0.2f) < S(EBushidoFallKind::Right, G::LegLeft, 0.2f));
	TestEqual(TEXT("No fim tudo mole"), S(EBushidoFallKind::Left, G::LegRight, 2.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallGetUpChoiceTest, "Bushido.Fall.Rules.GetUpChoice", BushidoTest::Flags)
bool FBushidoFallGetUpChoiceTest::RunTest(const FString&)
{
	TArray<FBushidoGetUpVariant> V;
	TestEqual(TEXT("Sem variacoes: nenhuma"), FBushidoFallRules::ChooseGetUp(V, EBushidoBodyOrientation::FaceUp), INDEX_NONE);
	FBushidoGetUpVariant Any; Any.bAnyOrientation = true;
	FBushidoGetUpVariant Up; Up.Orientation = EBushidoBodyOrientation::FaceUp;
	V = { Any, Up };
	TestEqual(TEXT("De costas: a especifica vence a reserva"), FBushidoFallRules::ChooseGetUp(V, EBushidoBodyOrientation::FaceUp), 1);
	TestEqual(TEXT("De brucos sem especifica: reserva"), FBushidoFallRules::ChooseGetUp(V, EBushidoBodyOrientation::FaceDown), 0);
	TestTrue(TEXT("Grogue levanta mais devagar"), FBushidoFallRules::GetUpPlayRate(1.f, 0.8f) < FBushidoFallRules::GetUpPlayRate(1.f, 0.1f));

	// Orientacao: deitado com a cabeca em +X; quadril na origem.
	const FVector Pelvis(0.f, 0.f, 15.f), Head(80.f, 0.f, 15.f);
	TestTrue(TEXT("Barriga para cima"), FBushidoFallRules::Orientation(Pelvis, Head, FVector(-10.f, 10.f, 15.f), FVector(-10.f, -10.f, 15.f)) == EBushidoBodyOrientation::FaceUp);
	TestTrue(TEXT("Barriga para baixo"), FBushidoFallRules::Orientation(Pelvis, Head, FVector(-10.f, -10.f, 15.f), FVector(-10.f, 10.f, 15.f)) == EBushidoBodyOrientation::FaceDown);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallBodyProxyTest, "Bushido.Fall.World.BodyFollowsLegDamage", BushidoTest::Flags)
bool FBushidoFallBodyProxyTest::RunTest(const FString&)
{
	// Sem malha: so a regra. Perna direita machucada -> corpo de referencia deitado a direita do lutador.
	BushidoTest::FArena Arena;
	FBushidoDamageProfile P; P.LegRight = 40.f;
	Arena.B->EnterDownedWithProfile(P);
	FVector Feet, Head;
	Arena.B->GetDownedBody(Feet, Head);
	const float Side = FVector::DotProduct((Head - Feet).GetSafeNormal(), Arena.B->GetActorRightVector());
	TestTrue(TEXT("Corpo deitado para a direita"), Side > 0.9f);
	TestTrue(TEXT("Corpo na lona"), Head.Z < Arena.B->GetActorLocation().Z - 60.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallLegKicksTest, "Bushido.Fall.World.LegKicksKnockSideways", BushidoTest::Flags)
bool FBushidoFallLegKicksTest::RunTest(const FString&)
{
	// Chutes baixos ate cair: a queda tem que ir para o lado da perna que apanhou.
	BushidoTest::FArena Arena;
	for (int32 i = 0; i < 30 && !Arena.B->IsDowned(); ++i)
	{
		Arena.A->TryStrike(EBushidoStrikeType::LegKick);
		Arena.Tick(0.8f);
	}
	TestTrue(TEXT("Caiu de tanto chute na perna"), Arena.B->IsDowned());
	const FBushidoDamageProfile P = Arena.B->GetDamageProfile();
	AddInfo(FString::Printf(TEXT("perna E %.0f D %.0f; queda %s (%.2f, %.2f)"), P.LegLeft, P.LegRight,
		*UEnum::GetValueAsString(Arena.B->GetFallPlan().Kind), Arena.B->GetFallPlan().LocalDirection.X, Arena.B->GetFallPlan().LocalDirection.Y));
	TestTrue(TEXT("Queda de lado (perna)"), Arena.B->GetFallPlan().Kind == EBushidoFallKind::Left || Arena.B->GetFallPlan().Kind == EBushidoFallKind::Right);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFallPhysicsTest, "Bushido.Content.PhysicsFall", BushidoTest::Flags)
bool FBushidoFallPhysicsTest::RunTest(const FString&)
{
	UBushidoFighterData* Data = LoadObject<UBushidoFighterData>(nullptr, TEXT("/Game/Bushido/Data/DA_Fighter_Opponent.DA_Fighter_Opponent"));
	if (!TestNotNull(TEXT("DataAsset"), Data))
	{
		return false;
	}
	struct FCase { const TCHAR* Name; FBushidoDamageProfile Profile; };
	FCase Cases[4];
	Cases[0].Name = TEXT("barriga"); Cases[0].Profile.Body = 40.f;
	Cases[1].Name = TEXT("perna esquerda"); Cases[1].Profile.LegLeft = 40.f;
	Cases[2].Name = TEXT("perna direita"); Cases[2].Profile.LegRight = 40.f;
	Cases[3].Name = TEXT("cabeca"); Cases[3].Profile.Head = 40.f;

	for (const FCase& Case : Cases)
	{
		BushidoTest::FArena Arena(300.f, Data, Data, true);
		Arena.Tick(0.3f);
		ABushidoFighter* F = Arena.B;
		const FVector Start = F->GetActorLocation();
		F->EnterDownedWithProfile(Case.Profile);
		if (!TestTrue(FString::Printf(TEXT("%s: entrou em fisica"), Case.Name), F->IsRagdolling()))
		{
			continue;
		}
		Arena.Tick(2.5f);
		const USkeletalMeshComponent* Mesh = F->GetMesh();
		const FVector Pelvis = Mesh->GetSocketLocation(TEXT("pelvis"));
		const FVector HeadBone = Mesh->GetSocketLocation(TEXT("head"));
		const FVector Moved = HeadBone - Start;
		const float Fwd = FVector::DotProduct(Moved, F->GetActorForwardVector());
		const float Right = FVector::DotProduct(Moved, F->GetActorRightVector());
		const float Canvas = Start.Z - 92.f;
		FVector Feet, ProxyHead;
		F->GetDownedBody(Feet, ProxyHead);
		const float ProxyError = FVector::Dist2D(HeadBone, ProxyHead);
		AddInfo(FString::Printf(TEXT("%s: cabeca foi %.0f cm para a frente, %.0f cm para a direita; quadril a %.0f cm e cabeca a %.0f cm da lona; cabeca a %.0f cm da referencia"),
			Case.Name, Fwd, Right, Pelvis.Z - Canvas, HeadBone.Z - Canvas, ProxyError));
		TestTrue(FString::Printf(TEXT("%s: deitado (cabeca a menos de 50 cm da lona)"), Case.Name), HeadBone.Z - Canvas < 50.f);
		if (Case.Profile.Body > 0.f) { TestTrue(TEXT("barriga: caiu para a frente"), Fwd > 40.f); }
		if (Case.Profile.LegLeft > 0.f) { TestTrue(TEXT("perna esquerda: caiu para a esquerda"), Right < -40.f); }
		if (Case.Profile.LegRight > 0.f) { TestTrue(TEXT("perna direita: caiu para a direita"), Right > 40.f); }
		if (Case.Profile.Head > 0.f) { TestTrue(TEXT("cabeca: caiu para tras"), Fwd < -40.f); }
		if (ProxyError > 80.f)
		{
			AddWarning(FString::Printf(TEXT("%s: fisica longe da referencia (%.0f cm) - ajustar FallSpeed/BodyLength"), Case.Name, ProxyError));
		}

		// Levanta: fisica sai e a malha volta para a capsula.
		Arena.Tick(Data->DownedDuration + 0.05f);
		Arena.Tick(FMath::Max(F->GetGetUpPlan().TotalTime(), Data->Fall.GetUpBlendTime) + 0.3f);
		TestFalse(FString::Printf(TEXT("%s: levantou"), Case.Name), F->IsDowned());
		TestFalse(FString::Printf(TEXT("%s: saiu da fisica"), Case.Name), F->IsRagdolling());
		TestTrue(FString::Printf(TEXT("%s: malha presa a capsula de novo"), Case.Name), Mesh->GetAttachParent() == F->GetCapsuleComponent());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFlinchRulesTest, "Bushido.Flinch.Rules", BushidoTest::Flags)
bool FBushidoFlinchRulesTest::RunTest(const FString&)
{
	using P = EBushidoFlinchPart;
	TestTrue(TEXT("Bloqueado: bracos"), FBushidoFallRules::FlinchPart(true, true, false, 0.f) == P::Arms);
	TestTrue(TEXT("Cabeca"), FBushidoFallRules::FlinchPart(false, true, false, 0.f) == P::Head);
	TestTrue(TEXT("Corpo"), FBushidoFallRules::FlinchPart(false, false, false, 0.f) == P::Torso);
	TestTrue(TEXT("Perna pelo lado do impacto"), FBushidoFallRules::FlinchPart(false, false, true, -5.f) == P::LegLeft && FBushidoFallRules::FlinchPart(false, false, true, 5.f) == P::LegRight);
	const FBushidoFlinchSettings S;
	TestTrue(TEXT("Golpe forte empurra mais"), FBushidoFallRules::FlinchSpeed(18.f, false, S) > FBushidoFallRules::FlinchSpeed(5.f, false, S));
	TestTrue(TEXT("Bloqueado empurra menos"), FBushidoFallRules::FlinchSpeed(10.f, true, S) < FBushidoFallRules::FlinchSpeed(10.f, false, S));
	TestTrue(TEXT("Tem teto"), FBushidoFallRules::FlinchSpeed(1000.f, false, S) <= S.MaxSpeed);
	TestTrue(TEXT("Peso sobe rapido"), FBushidoFallRules::FlinchWeight(0.05f, 0.4f) > 0.9f);
	TestTrue(TEXT("Peso volta a zero"), FBushidoFallRules::FlinchWeight(0.4f, 0.4f) == 0.f && FBushidoFallRules::FlinchWeight(0.3f, 0.4f) < 0.3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoFlinchWorldTest, "Bushido.Content.PhysicsFlinch", BushidoTest::Flags)
bool FBushidoFlinchWorldTest::RunTest(const FString&)
{
	UBushidoFighterData* DataA = LoadObject<UBushidoFighterData>(nullptr, TEXT("/Game/Bushido/Data/DA_Fighter_Greybox.DA_Fighter_Greybox"));
	UBushidoFighterData* DataB = LoadObject<UBushidoFighterData>(nullptr, TEXT("/Game/Bushido/Data/DA_Fighter_Opponent.DA_Fighter_Opponent"));
	if (!TestNotNull(TEXT("DataAssets"), DataA) || !TestNotNull(TEXT("DataAssets"), DataB))
	{
		return false;
	}
	BushidoTest::FArena Arena(90.f, DataA, DataB, true);
	Arena.Tick(0.3f);
	const USkeletalMeshComponent* Mesh = Arena.B->GetMesh();
	auto HeadDir = [Mesh]() { return (Mesh->GetSocketLocation(TEXT("head")) - Mesh->GetSocketLocation(TEXT("spine_03"))).GetSafeNormal(); };
	const FVector Push = (Arena.B->GetActorLocation() - Arena.A->GetActorLocation()).GetSafeNormal2D();

	const FVector Before = HeadDir();
	Arena.A->TryStrike(EBushidoStrikeType::Cross);
	float MaxAngle = 0.f;
	float MaxAlongPush = -1.f;
	bool bFlinched = false;
	for (float T = 0.f; T < 0.6f; T += 1.f / 60.f)
	{
		Arena.Tick(1.f / 60.f);
		bFlinched |= Arena.B->IsFlinching();
		const FVector Now = HeadDir();
		MaxAngle = FMath::Max(MaxAngle, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Now, Before), -1.f, 1.f))));
		MaxAlongPush = FMath::Max(MaxAlongPush, FVector::DotProduct(Now - Before, Push));
	}
	Arena.Tick(0.8f);
	const float After = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(HeadDir(), Before), -1.f, 1.f)));
	AddInfo(FString::Printf(TEXT("direto: cabeca girou ate %.1f graus (para tras %.2f); depois de 1,4 s esta a %.1f graus da pose inicial"), MaxAngle, MaxAlongPush, After));
	TestTrue(TEXT("Reacao fisica disparou"), bFlinched);
	TestTrue(TEXT("A cabeca estalou (mais de 8 graus)"), MaxAngle > 8.f);
	TestTrue(TEXT("Estalou na direcao do golpe"), MaxAlongPush > 0.05f);
	TestFalse(TEXT("A reacao terminou"), Arena.B->IsFlinching());
	TestTrue(TEXT("A cabeca voltou (menos de 6 graus da pose)"), After < 6.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
