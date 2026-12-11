#include "Match/BushidoGameMode.h"

#include "Core/BushidoLog.h"
#include "EngineUtils.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoFighterData.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Referee/BushidoReferee.h"
#include "UI/BushidoHUD.h"
#include "Match/BushidoBroadcastCamera.h"
#include "Fighters/BushidoFighterBrain.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

ABushidoGameMode::ABushidoGameMode()
{
	DefaultPawnClass = ABushidoFighter::StaticClass();
	HUDClass = ABushidoHUD::StaticClass();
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
			PlayerFighter->OnKnockedOut.AddUObject(this, &ABushidoGameMode::HandleKnockout);
			Opp->OnKnockedOut.AddUObject(this, &ABushidoGameMode::HandleKnockout);
			if (bAIOpponent && !Opp->FindComponentByClass<UBushidoFighterBrain>())
			{
				UBushidoFighterBrain* Brain = NewObject<UBushidoFighterBrain>(Opp, TEXT("Brain"));
				Brain->RegisterComponent();
			}
			if (bBroadcastCamera && GetWorld())
			{
				BroadcastCamera = GetWorld()->SpawnActor<ABushidoBroadcastCamera>();
				if (BroadcastCamera)
				{
					BroadcastCamera->SetFighters(PlayerFighter, Opp);
					NewPlayer->SetViewTarget(BroadcastCamera);
				}
			}
			if (bUseReferee)
			{
				Referee = NewObject<UBushidoReferee>(this);
				Referee->Init(PlayerFighter, Opp, MatchSettings, RingCenter);
				Referee->OnDecision.AddUObject(this, &ABushidoGameMode::HandleDecision);
				GetWorldTimerManager().SetTimer(RefereeTimer, this, &ABushidoGameMode::TickReferee, UBushidoReferee::Step, true);
			}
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

void ABushidoGameMode::TickReferee()
{
	if (Referee)
	{
		Referee->Tick(UBushidoReferee::Step);
	}
}

void ABushidoGameMode::HandleDecision(const FBushidoDecision& Decision)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, RestartDelay, FColor::Yellow, FString::Printf(TEXT("DECISAO DOS JUIZES: vence %s (%.0f x %.0f) - %s"),
			Decision.Winner == 0 ? TEXT("o jogador") : TEXT("o oponente"), Decision.ScoreA, Decision.ScoreB, *Decision.Reason));
	}
	if (UWorld* World = GetWorld(); World && !RestartTimer.IsValid())
	{
		World->GetTimerManager().SetTimer(RestartTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
		}), FMath::Max(RestartDelay, 0.5f), false);
	}
}

void ABushidoGameMode::HandleKnockout(ABushidoFighter* Loser)
{
	const ABushidoFighter* Winner = Loser ? Loser->GetOpponent() : nullptr;
	UE_LOG(LogBushido, Log, TEXT("NOCAUTE! Vencedor: %s"), *GetNameSafe(Winner));
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, RestartDelay, FColor::Red, FString::Printf(TEXT("NOCAUTE!  Vencedor: %s"), *GetNameSafe(Winner)));
	}
	if (UWorld* World = GetWorld(); World && !RestartTimer.IsValid())
	{
		World->GetTimerManager().SetTimer(RestartTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
		}), FMath::Max(RestartDelay, 0.5f), false);
	}
}
