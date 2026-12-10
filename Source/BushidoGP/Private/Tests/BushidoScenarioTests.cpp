#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "BushidoTestArena.h"
#include "Match/BushidoFightScenario.h"

// Um teste por cenario em /Game/Bushido/Scenarios (Bushido.Scenario.<nome>), descobertos sozinhos.
// Os cenarios sao gerados por Tools/Python/build_scenarios.py: edite o script, nao o asset.

namespace BushidoScenarioTest
{
	const TCHAR* const Folder = TEXT("/Game/Bushido/Scenarios");
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FBushidoScenarioTest, "Bushido.Scenario", BushidoTest::Flags)

void FBushidoScenarioTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ BushidoScenarioTest::Folder }, true);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByPath(FName(BushidoScenarioTest::Folder), Assets, true);
	for (const FAssetData& Asset : Assets)
	{
		if (Asset.AssetClassPath == UBushidoFightScenario::StaticClass()->GetClassPathName())
		{
			OutBeautifiedNames.Add(Asset.AssetName.ToString());
			OutTestCommands.Add(Asset.GetObjectPathString());
		}
	}
}

bool FBushidoScenarioTest::RunTest(const FString& Parameters)
{
	const UBushidoFightScenario* Scenario = LoadObject<UBushidoFightScenario>(nullptr, *Parameters);
	if (!TestNotNull(TEXT("Cenario carrega"), Scenario))
	{
		return false;
	}
	AddInfo(FString::Printf(TEXT("%s: %s"), *Scenario->Title, *Scenario->Description));

	UBushidoFighterData* DataA = Scenario->bUseRealContent ? Scenario->A.Data.LoadSynchronous() : nullptr;
	UBushidoFighterData* DataB = Scenario->bUseRealContent ? Scenario->B.Data.LoadSynchronous() : nullptr;
	BushidoTest::FArena Arena(100.f, DataA, DataB, /*bWithCanvas*/ true);
	Arena.Tick(0.2f);

	FBushidoScenarioRunner Runner(Scenario, Arena.A, Arena.B, FVector(0.f, 0.f, 0.f));
	Runner.Setup();
	constexpr float Dt = 1.f / 60.f;
	float Elapsed = 0.f;
	while (Runner.Update(Elapsed))
	{
		Arena.Tick(Dt);
		Elapsed += Dt;
	}

	const bool bKnown = !Scenario->KnownIssue.IsEmpty();
	for (const FBushidoScenarioResult& R : Runner.GetResults())
	{
		if (R.bPassed)
		{
			AddInfo(TEXT("OK  ") + R.Message);
		}
		else if (bKnown)
		{
			AddWarning(FString::Printf(TEXT("PROBLEMA CONHECIDO (%s): %s"), *Scenario->KnownIssue, *R.Message));
		}
		else
		{
			AddError(TEXT("FALHOU  ") + R.Message);
		}
	}
	TestTrue(TEXT("O cenario tem verificacoes"), Runner.GetResults().Num() > 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
