#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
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

	/** Gera um oponente parado (sem IA ainda) para treino no greybox. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Bushido")
	bool bSpawnTrainingOpponent = true;

private:
	UClass* ResolveFighterClass() const;
	void HandleKnockout(ABushidoFighter* Loser);

	FTimerHandle RestartTimer;
	ABushidoFighter* SpawnOpponentFor(ABushidoFighter* PlayerFighter);
};
