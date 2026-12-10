#pragma once

// Arena de teste compartilhada pelos Automation Tests do BUSHIDO GP (so em builds com testes).
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Animation/BushidoFighterAnimInstance.h"
#include "Combat/BushidoCombatTypes.h"
#include "Core/BushidoGameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoVitalsAttributeSet.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "Fighters/BushidoFighterData.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"

namespace BushidoTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	inline FBushidoStrikeSpec Strike(const FGameplayTag& Region, float Damage)
	{
		FBushidoStrikeSpec S;
		S.Region = Region;
		S.Damage = Damage;
		return S;
	}

	/** Mundo de jogo minimo, sem interface, com dois lutadores frente a frente. */
	struct FArena
	{
		UWorld* World = nullptr;
		ABushidoFighter* A = nullptr;
		ABushidoFighter* B = nullptr;

		explicit FArena(float Distance = 100.f, UBushidoFighterData* DataA = nullptr, UBushidoFighterData* DataB = nullptr, bool bWithCanvas = false)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("BushidoTestArena"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			// Sem GameMode o mundo nao "comeca a jogar": dispara o BeginPlay manualmente.
			World->GetWorldSettings()->NotifyBeginPlay();

			if (bWithCanvas)
			{
				// Lona na altura dos pes (capsula em z=200, meia-altura 92) para a queda por fisica ter onde cair.
				AStaticMeshActor* Canvas = World->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, 108.f - 50.f), FRotator::ZeroRotator);
				Canvas->SetMobility(EComponentMobility::Movable);
				Canvas->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				Canvas->SetActorScale3D(FVector(20.f, 20.f, 1.f));
				Canvas->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			}
			A = Spawn(FVector(0.f, 0.f, 200.f), FRotator::ZeroRotator, DataA);
			B = Spawn(FVector(Distance, 0.f, 200.f), FRotator(0.f, 180.f, 0.f), DataB);
			A->SetOpponent(B);
			B->SetOpponent(A);
		}

		~FArena()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Spawn adiado para o FighterData valer no BeginPlay (atributos, malha, MetaHuman). */
		ABushidoFighter* Spawn(const FVector& Location, const FRotator& Rotation, UBushidoFighterData* Data = nullptr) const
		{
			const FTransform Transform(Rotation, Location);
			ABushidoFighter* F = World->SpawnActorDeferred<ABushidoFighter>(ABushidoFighter::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Data)
			{
				F->SetFighterData(Data);
			}
			F->FinishSpawning(Transform);
			F->GetCharacterMovement()->GravityScale = 0.f;
			return F;
		}

		void Tick(float Seconds) const
		{
			constexpr float Dt = 1.f / 60.f;
			for (float T = 0.f; T < Seconds; T += Dt)
			{
				// O TimerManager so roda uma vez por frame da engine; fora do loop principal o contador nao anda.
				++GFrameCounter;
				// Sem coleta de lixo no meio do teste: a purga incremental de arenas anteriores
				// derruba o processo no destrutor do ABuoyancyManager (plugin Water, UE 5.8).
				GEngine->DelayGarbageCollection();
				World->Tick(LEVELTICK_All, Dt);
			}
		}

		static float Health(const ABushidoFighter* F) { return F->GetVitals()->GetHealth(); }
		static float Stamina(const ABushidoFighter* F) { return F->GetVitals()->GetStamina(); }
		static void SetHealth(ABushidoFighter* F, float V)
		{
			F->GetAbilitySystemComponent()->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), V);
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
