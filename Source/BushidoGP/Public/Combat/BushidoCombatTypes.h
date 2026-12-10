#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BushidoCombatTypes.generated.h"

/** Golpes do greybox (Fase 1). Cada um tem uma ability C++ e uma montagem no UBushidoFighterData. */
UENUM(BlueprintType)
enum class EBushidoStrikeType : uint8
{
	Jab,
	Cross,
	BodyKick,
	LegKick,
	Knee,
	SoccerKick,	// tiro de meta: so contra oponente caido
	Stomp,		// pisao: so contra oponente caido
	Upkick		// pedalada: so quando o proprio lutador esta caido
};

/** Frame data e regras de um golpe. Tempos em segundos desde a ativacao. */
USTRUCT(BlueprintType)
struct FBushidoStrikeSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Golpe", meta = (ClampMin = "0"))
	float StaminaCost = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Golpe", meta = (ClampMin = "0"))
	float Damage = 5.f;

	/** Damage.Region.Head / Body / Leg. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Golpe")
	FGameplayTag Region;

	/** Osso do Manny que acerta (hand_l, hand_r, foot_r, calf_r...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hitbox")
	FName HitBone = TEXT("hand_l");

	/** Raio da esfera de acerto em volta do osso (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hitbox", meta = (ClampMin = "1"))
	float HitRadius = 14.f;

	/** Alcance usado quando nao ha malha/osso (cm a frente do lutador). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hitbox", meta = (ClampMin = "0"))
	float Reach = 70.f;

	/** Altura do ponto de acerto sem malha (cm acima do centro da capsula). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hitbox")
	float FallbackHeight = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frame data", meta = (ClampMin = "0"))
	float ActiveStart = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frame data", meta = (ClampMin = "0"))
	float ActiveEnd = 0.24f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frame data", meta = (ClampMin = "0"))
	float Recovery = 0.2f;

	/** Segundos pulados no inicio da animacao (clipes com preparacao longa). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacao", meta = (ClampMin = "0"))
	float MontageStartTime = 0.f;

	/** Velocidade da animacao. O frame data acima e em tempo de jogo, independente disto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animacao", meta = (ClampMin = "0.1"))
	float MontagePlayRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Regras")
	bool bTargetMustBeDowned = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Regras")
	bool bOnlyWhileDowned = false;
};

/** Resultado de um acerto depois das regras de guarda. */
USTRUCT(BlueprintType)
struct FBushidoHitOutcome
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Golpe")
	float Damage = 0.f;

	/** Stamina que o defensor perde ao bloquear. */
	UPROPERTY(BlueprintReadOnly, Category = "Golpe")
	float DefenderStaminaDrain = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Golpe")
	bool bBlocked = false;
};

/** Regras puras de combate (sem mundo, testaveis). */
struct BUSHIDOGP_API FBushidoCombatRules
{
	/** Fracao do dano que passa pela guarda. */
	static constexpr float BlockedDamageFraction = 0.2f;
	/** Fracao do dano convertida em perda de stamina do defensor ao bloquear. */
	static constexpr float BlockStaminaDrainFraction = 0.5f;

	/** Aplica guarda: alta protege cabeca, baixa protege corpo; perna e oponente caido nao bloqueiam. */
	static FBushidoHitOutcome ResolveHit(const FBushidoStrikeSpec& Strike, const FGameplayTagContainer& DefenderTags);

	/**
	 * O golpe pode atingir o alvo no estado dele? Caido, so golpe de chao (tiro de meta, pisao);
	 * em pe, golpe de chao nao vale. A capsula do caido continua em pe, entao a regra vem antes da hitbox.
	 */
	static bool CanHitTarget(const FBushidoStrikeSpec& Strike, bool bTargetDowned) { return Strike.bTargetMustBeDowned == bTargetDowned; }

	/** Folga (cm) entre a esfera do golpe e a capsula vertical do alvo; <= 0 = encostou. */
	static float SphereCapsuleGap(const FVector& Point, float Radius, const FVector& CapsuleCenter, float CapsuleRadius, float CapsuleHalfHeight);

	/** Esfera (ponto, raio) toca a capsula vertical do alvo? */
	static bool SphereTouchesCapsule(const FVector& Point, float Radius, const FVector& CapsuleCenter, float CapsuleRadius, float CapsuleHalfHeight);
};
