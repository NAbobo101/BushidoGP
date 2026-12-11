#pragma once

#include "CoreMinimal.h"
#include "Combat/BushidoCombatTypes.h"
#include "BushidoReactionTypes.generated.h"

/** Intensidade e tempos da reacao ao golpe (no UBushidoFighterData). ADR 0008. */
USTRUCT(BlueprintType)
struct FBushidoReactionSettings
{
	GENERATED_BODY()

	/** Dano que da a reacao "padrao" (escala 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "1"))
	float ReferenceDamage = 9.f;

	/** Limites da escala (golpe fraco ainda mostra; golpe muito forte nao quebra o corpo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float MinScale = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float MaxScale = 1.6f;

	/** Grogue reage mais e por mais tempo (fracao extra no atordoamento maximo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float DazeAmplify = 0.5f;

	/** Multiplicador geral (queixo/corpo mais duro reage menos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float Intensity = 1.f;
};

/** Pose de reacao (graus, em relacao a quem apanha) e efeitos. */
struct FBushidoReaction
{
	float ForwardFold = 0.f;	// + tronco dobra para a frente, - arqueia para tras
	float SideLean = 0.f;		// + inclina para a esquerda de quem apanha, - para a direita
	float HeadBack = 0.f;		// + cabeca/queixo para tras (cima), - cabeca baixa
	float HeadTurn = 0.f;		// + rosto gira para a direita de quem apanha, - para a esquerda
	float HeadTilt = 0.f;		// + orelha esquerda para cima (inclina para a direita), - o contrario
	float LegSwing = 0.f;		// perna atingida: + vai para tras
	float KneeBend = 0.f;		// perna atingida: + joelho cede
	int32 LegSide = 0;			// perna atingida: +1 direita, -1 esquerda, 0 nenhuma
	float Duration = 0.f;		// s
	float KnockbackCm = 0.f;	// recuo (passo para tras), na direcao do golpe
	const TCHAR* Name = TEXT("");

	FBushidoReaction Scaled(float Weight) const;
};

/** Regras puras da reacao (testaveis). */
struct BUSHIDOGP_API FBushidoReactionRules
{
	/**
	 * ImpactSide: +1 golpe chega pela direita de quem apanha, -1 pela esquerda, 0 de frente.
	 */
	static FBushidoReaction Choose(const FGameplayTag& Region, EBushidoStrikeTrajectory Trajectory, int32 ImpactSide, bool bBlocked,
		float Damage, float Daze, const FBushidoReactionSettings& S);

	/** Peso da pose no instante Elapsed (ataque rapido, segura, volta suave). */
	static float Envelope(float Elapsed, float Duration);
};
