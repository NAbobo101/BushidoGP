#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "BushidoTestArena.h"
#include "Referee/BushidoReferee.h"
#include "UI/BushidoHUD.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoHudModelTest, "Bushido.UI.HudModel", BushidoTest::Flags)
bool FBushidoHudModelTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(100.f);
	FBushidoMatchSettings S;
	S.RoundLengths = { 3.f, 2.f };
	S.IntervalLength = 1.f;
	UBushidoReferee* Ref = NewObject<UBushidoReferee>();
	Ref->Init(Arena.A, Arena.B, S, FVector::ZeroVector);

	FBushidoHudModel M = FBushidoHudModel::Build(Arena.A, Arena.B, Ref);
	TestEqual(TEXT("Relogio do round 1"), M.Clock, FString(TEXT("R1 00:03")));
	TestEqual(TEXT("Barras cheias"), M.A.Health, 1.f);
	TestTrue(TEXT("Sem faixa no inicio"), M.Banner.IsEmpty());

	BushidoTest::FArena::SetHealth(Arena.B, 50.f);
	Arena.B->SetDaze(0.7f);
	M = FBushidoHudModel::Build(Arena.A, Arena.B, Ref);
	TestEqual(TEXT("Consciencia pela metade"), M.B.Health, 0.5f, 0.001f);
	TestEqual(TEXT("Estado grogue"), M.B.State, FString(TEXT("GROGUE")));

	for (float T = 0.f; T < 3.2f; T += UBushidoReferee::Step) { Ref->Tick(UBushidoReferee::Step); }
	M = FBushidoHudModel::Build(Arena.A, Arena.B, Ref);
	TestTrue(TEXT("Faixa do intervalo"), M.Banner.StartsWith(TEXT("INTERVALO")));

	Arena.B->EnterDowned();
	M = FBushidoHudModel::Build(Arena.A, Arena.B, Ref);
	TestEqual(TEXT("Estado caido"), M.B.State, FString(TEXT("CAIDO")));

	for (float T = 0.f; T < 3.5f; T += UBushidoReferee::Step) { Ref->Tick(UBushidoReferee::Step); }
	M = FBushidoHudModel::Build(Arena.A, Arena.B, Ref);
	AddInfo(M.Banner);
	TestTrue(TEXT("Faixa da decisao no fim"), M.Banner.StartsWith(TEXT("DECISAO")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
