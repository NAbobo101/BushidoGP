#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Match/BushidoRingTypes.h"
#include "Referee/BushidoMatchRules.h"
#include "BushidoGameMode.generated.h"

class ABushidoFighter;
class UBushidoFighterData;

/**
 * GameMode da luta (greybox): jogador num PlayerStart, oponente no PlayerStart mais distante.
 * A classe do lutador vem de config (DefaultGame.ini), para apontar para o BP_BushidoFighter sem hardcode.
 */
UCLASS(Config = Game)
class BUSHIDOGP_API ABushidoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABushidoGameMode();

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

protected:
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido")
	TSoftClassPtr<ABushidoFighter> FighterClass;

	/** Arquetipo do jogador e do oponente de treino (DataAssets em /Game/Bushido/Data). */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido")
	TSoftObjectPtr<UBushidoFighterData> PlayerFighterData;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido")
	TSoftObjectPtr<UBushidoFighterData> OpponentFighterData;

	/** Segundos entre o nocaute e o reinicio da luta. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido", meta = (ClampMin = "0"))
	float RestartDelay = 6.f;

	/** Centro do ringue e meia-largura entre as cordas (cm): 6x6 m -> 300. Usado pelo levantar nas cordas. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido|Ringue")
	FVector RingCenter = FVector::ZeroVector;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido|Ringue", meta = (ClampMin = "100"))
	float RingInnerHalfSize = 300.f;

	/** Cordas: quanto cedem e com que forca devolvem. */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Ringue")
	FBushidoRopeSettings Ropes;

public:
	const FVector& GetRingCenter() const { return RingCenter; }
	const class UBushidoReferee* GetReferee() const { return Referee; }
	float GetRingHalfSize() const { return RingInnerHalfSize; }
	const FBushidoRopeSettings& GetRopeSettings() const { return Ropes; }

	/** Distancia (cm, no plano) ate a corda mais proxima; negativa fora do ringue. */
	float DistanceToRopes(const FVector& Location) const
	{
		const FVector D = Location - RingCenter;
		return RingInnerHalfSize - FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y));
	}

protected:
	/** Regras da luta (relogio 10/5/5, cartao amarelo, juizes, reset de centro). */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Luta")
	FBushidoMatchSettings MatchSettings;

	/** O oponente de treino luta (IA). Desligado: fica parado (saco de pancada). */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido|Luta")
	bool bAIOpponent = true;

	/** Camera de transmissao (lateral, enquadra os dois). Desligada: camera atras do jogador. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido|Camera")
	bool bBroadcastCamera = true;

	UPROPERTY(Transient)
	TObjectPtr<class ABushidoBroadcastCamera> BroadcastCamera;

	/** Liga o arbitro (relogio, cartoes, decisao). */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido|Luta")
	bool bUseReferee = true;

	UPROPERTY(Transient)
	TObjectPtr<class UBushidoReferee> Referee;

	FTimerHandle RefereeTimer;
	void TickReferee();
	void HandleDecision(const FBushidoDecision& Decision);

	/** Gera um oponente parado (sem IA ainda) para treino no greybox. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido")
	bool bSpawnTrainingOpponent = true;

private:
	UClass* ResolveFighterClass() const;
	void HandleKnockout(ABushidoFighter* Loser);

	FTimerHandle RestartTimer;
	ABushidoFighter* SpawnOpponentFor(ABushidoFighter* PlayerFighter);
};
