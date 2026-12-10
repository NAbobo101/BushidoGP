#pragma once

#include "CoreMinimal.h"
#include "BushidoDazeTypes.generated.h"

/**
 * Queixo do lutador: quanto cada golpe na cabeca atordoa e quanto tempo leva para clarear.
 * Atordoamento (Daze, 0..1) e o estado de agora; HeadDamage continua sendo o dano acumulado da luta.
 */
USTRUCT(BlueprintType)
struct FBushidoDazeSettings
{
	GENERATED_BODY()

	/** Atordoamento por ponto de dano na cabeca (1/45: nove jabs seguidos derrubam um queixo medio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Queixo", meta = (ClampMin = "0"))
	float DazePerHeadDamage = 1.f / 45.f;

	/** Segundos sem levar golpe na cabeca ate comecar a clarear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Queixo", meta = (ClampMin = "0"))
	float RecoveryDelay = 2.f;

	/** Quanto clareia por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Queixo", meta = (ClampMin = "0"))
	float RecoveryRate = 0.08f;

	/** A partir daqui as pernas comecam a falhar (anda devagar, golpe lento, balanca). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Queixo", meta = (ClampMin = "0", ClampMax = "1"))
	float WobbleThreshold = 0.35f;

	/** Velocidade de andar com atordoamento maximo (fracao). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efeitos", meta = (ClampMin = "0", ClampMax = "1"))
	float MinMoveSpeed = 0.55f;

	/** Golpes ficam ate esta fracao mais lentos com atordoamento maximo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efeitos", meta = (ClampMin = "0"))
	float StrikeSlowdown = 0.3f;

	/** Balanco do corpo (graus) com atordoamento maximo. So visual. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efeitos", meta = (ClampMin = "0"))
	float SwayDegrees = 6.f;
};

/** Regras puras do atordoamento (sem mundo, testaveis). */
struct BUSHIDOGP_API FBushidoDazeRules
{
	/** Atordoamento depois de um golpe na cabeca. */
	static float AfterHeadHit(float Daze, float HeadDamage, const FBushidoDazeSettings& S);

	/** Atordoamento depois de DeltaSeconds, dado ha quanto tempo foi o ultimo golpe na cabeca. */
	static float Recover(float Daze, float DeltaSeconds, float SinceLastHeadHit, const FBushidoDazeSettings& S);

	/** 0 abaixo do limiar, 1 no maximo: o quanto as pernas estao falhando. */
	static float Wobble(float Daze, const FBushidoDazeSettings& S);

	/** As pernas cedem (cai mesmo com consciencia sobrando). */
	static bool LegsGiveOut(float Daze) { return Daze >= 1.f - KINDA_SMALL_NUMBER; }

	static float MoveSpeedMultiplier(float Daze, const FBushidoDazeSettings& S);

	/** Multiplicador dos tempos do golpe (>= 1). */
	static float StrikeTimeMultiplier(float Daze, const FBushidoDazeSettings& S);
};
