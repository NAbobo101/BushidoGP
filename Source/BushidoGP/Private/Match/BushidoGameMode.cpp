#include "Match/BushidoGameMode.h"

#include "Core/BushidoLog.h"
#include "EngineUtils.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoFighterData.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"

ABushidoGameMode::ABushidoGameMode()
{
	DefaultPawnClass = ABushidoFighter::StaticClass();
}

UClass* ABushidoGameMode::ResolveFighterClass() const
{
	if (!FighterClass.IsNull())
	{
		if (UClass* Loaded = FighterClass.LoadSynchronous())
		{
			return Loaded;
		}
		UE_LOG(LogBushido, Warning, TEXT("FighterClass '%s' nao carregou; usando ABushidoFighter"), *FighterClass.ToString());
	}
	return ABushidoFighter::StaticClass();
}

UClass* ABushidoGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	return ResolveFighterClass();
}

APawn* ABushidoGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	UWorld* World = GetWorld();
	UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	if (!World || !PawnClass || !PawnClass->IsChildOf(ABushidoFighter::StaticClass()))
	{
		return Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);
	}

	ABushidoFighter* Fighter = World->SpawnActorDeferred<ABushidoFighter>(PawnClass, SpawnTransform, nullptr, GetInstigator(),
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Fighter)
	{
		if (UBushidoFighterData* Data = PlayerFighterData.LoadSynchronous())
		{
			Fighter->SetFighterData(Data);
		}
		Fighter->FinishSpawning(SpawnTransform);
	}
	return Fighter;
}

void ABushidoGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);

	ABushidoFighter* PlayerFighter = NewPlayer ? Cast<ABushidoFighter>(NewPlayer->GetPawn()) : nullptr;
	if (bSpawnTrainingOpponent && PlayerFighter && !PlayerFighter->GetOpponent())
	{
		if (ABushidoFighter* Opp = SpawnOpponentFor(PlayerFighter))
		{
			PlayerFighter->SetOpponent(Opp);
			Opp->SetOpponent(PlayerFighter);
		}
	}
}

ABushidoFighter* ABushidoGameMode::SpawnOpponentFor(ABushidoFighter* PlayerFighter)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const FVector PlayerLocation = PlayerFighter->GetActorLocation();
	const APlayerStart* Farthest = nullptr;
	double BestDistSq = -1.0;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		const double DistSq = FVector::DistSquared(It->GetActorLocation(), PlayerLocation);
		if (DistSq > BestDistSq)
		{
			BestDistSq = DistSq;
			Farthest = *It;
		}
	}

	FTransform SpawnTransform;
	if (Farthest && BestDistSq > FMath::Square(100.0))
	{
		SpawnTransform = Farthest->GetActorTransform();
	}
	else
	{
		SpawnTransform = FTransform(PlayerFighter->GetActorRotation(), PlayerLocation + PlayerFighter->GetActorForwardVector() * 300.f);
	}

	ABushidoFighter* Opp = World->SpawnActorDeferred<ABushidoFighter>(ResolveFighterClass(), SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Opp)
	{
		UBushidoFighterData* Data = OpponentFighterData.IsNull() ? PlayerFighterData.LoadSynchronous() : OpponentFighterData.LoadSynchronous();
		if (Data)
		{
			Opp->SetFighterData(Data);
		}
		Opp->FinishSpawning(SpawnTransform);
		UE_LOG(LogBushido, Log, TEXT("Oponente de treino gerado: %s"), *Opp->GetName());
	}
	return Opp;
}
