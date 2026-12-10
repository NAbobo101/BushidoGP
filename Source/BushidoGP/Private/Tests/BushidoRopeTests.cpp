#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Match/BushidoRingRopes.h"
#include "Match/BushidoRingTypes.h"

// Cordas elasticas: limite do ringue em passo fixo (regra) e cordas visuais que cedem.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRopeRulesTest, "Bushido.Ropes.Rules", BushidoTest::Flags)
bool FBushidoRopeRulesTest::RunTest(const FString&)
{
	const FBushidoRopeSettings S;
	const FVector2D C(0.f, 0.f);
	TestTrue(TEXT("No centro: sem contato"), FBushidoRopeRules::Contact(FVector2D(0.f, 0.f), C, 300.f, 38.f).Side == INDEX_NONE);
	const FBushidoRopeContact East = FBushidoRopeRules::Contact(FVector2D(280.f, 10.f), C, 300.f, 38.f);
	TestTrue(TEXT("Perto da corda +X: lado 0"), East.Side == 0);
	TestEqual(TEXT("Passou 18 cm da linha"), East.Penetration, 18.f, 0.01f);
	TestTrue(TEXT("Normal para dentro (-X)"), East.Inward.Equals(FVector2D(-1.f, 0.f)));
	TestTrue(TEXT("Lado -Y"), FBushidoRopeRules::Contact(FVector2D(0.f, -290.f), C, 300.f, 38.f).Side == 3);
	TestEqual(TEXT("Trava em MaxGive alem da linha"), FBushidoRopeRules::Clamp(FVector2D(500.f, 0.f), C, 300.f, S).X, 300. - 38. + 25., 0.01);
	TestTrue(TEXT("Dentro: nao mexe"), FBushidoRopeRules::Clamp(FVector2D(100.f, 50.f), C, 300.f, S).Equals(FVector2D(100.f, 50.f)));
	TestTrue(TEXT("Mola empurra para dentro"), FBushidoRopeRules::PushBack(East, S).X < 0.f);
	TestEqual(TEXT("Curva do visual = quanto passou"), FBushidoRopeRules::Deflection(East, S), 18.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRopeWorldTest, "Bushido.Ropes.World.GiveAndReturn", BushidoTest::Flags)
bool FBushidoRopeWorldTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(400.f);
	ABushidoFighter* B = Arena.B;
	B->SetActorLocation(FVector(200.f, 0.f, 200.f));
	// Anda para fora por 2 s: a corda segura no maximo 25 cm alem da linha.
	float MaxX = 0.f;
	bool bAgainst = false;
	for (float T = 0.f; T < 2.f; T += 1.f / 60.f)
	{
		B->AddMovementInput(FVector(1.f, 0.f, 0.f), 1.f);
		Arena.Tick(1.f / 60.f);
		MaxX = FMath::Max(MaxX, static_cast<float>(B->GetActorLocation().X));
		bAgainst |= B->IsAgainstRopes();
	}
	AddInfo(FString::Printf(TEXT("mais longe: x=%.1f (linha das cordas a 300, corpo 38, cede 25 -> limite 287)"), MaxX));
	TestTrue(TEXT("Encostou nas cordas"), bAgainst);
	TestTrue(TEXT("Passou da linha (corda cedeu)"), MaxX > 300.f - 38.f + 5.f);
	TestTrue(TEXT("Nao passou do limite"), MaxX <= 287.5f);
	Arena.Tick(1.5f);
	AddInfo(FString::Printf(TEXT("1,5 s depois de parar: x=%.1f"), B->GetActorLocation().X));
	TestFalse(TEXT("A corda devolveu para dentro"), B->IsAgainstRopes());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoRopeVisualTest, "Bushido.Ropes.World.VisualBends", BushidoTest::Flags)
bool FBushidoRopeVisualTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(400.f);
	ABushidoRingRopes* Ropes = Arena.World->SpawnActor<ABushidoRingRopes>(FVector(0.f, 0.f, 108.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Cordas"), Ropes))
	{
		return false;
	}
	Arena.B->SetActorLocation(FVector(280.f, 40.f, 200.f));
	Arena.Tick(0.1f);
	Ropes->UpdateRopes();
	AddInfo(FString::Printf(TEXT("corda de cima do lado +X: %.1f cm; lado -X: %.1f cm"), Ropes->GetDeflection(0, 4), Ropes->GetDeflection(1, 4)));
	TestTrue(TEXT("Corda do lado encostado curvou"), Ropes->GetDeflection(0, 4) > 10.f);
	TestEqual(TEXT("Lado oposto reto"), Ropes->GetDeflection(1, 4), 0.f);

	Arena.B->EnterDowned();
	Arena.Tick(0.1f);
	Ropes->UpdateRopes();
	TestEqual(TEXT("Caido nao curva a corda de cima"), Ropes->GetDeflection(0, 4), 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
