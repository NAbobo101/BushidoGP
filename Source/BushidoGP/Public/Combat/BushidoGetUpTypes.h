#pragma once

#include "CoreMinimal.h"
#include "Combat/BushidoFallTypes.h"
#include "BushidoGetUpTypes.generated.h"

/** Fases do levantar (regra deterministica; a animacao/fisica so desenha). */
UENUM(BlueprintType)
enum class EBushidoGetUpPhase : uint8
{
	None,
	Turning,	// sai de deitado: senta (de costas) ou vira para quatro apoios (de brucos). Conta como caido.
	Base,		// sentado com a mao no chao / ajoelhado. Conta como caido (tiro de meta e pisao valem).
	Rising,		// subindo: ja nao esta no chao, mas nao golpeia nem defende.
	Unsteady	// em pe instavel: anda devagar; golpeia e defende.
};

UENUM(BlueprintType)
enum class EBushidoGetUpStyle : uint8
{
	TechnicalStandUp,	// de costas: senta na base, apoia a mao, tira o quadril e levanta
	Turtle,				// de brucos: quatro apoios -> ajoelhado -> em pe
	Ropes				// grogue perto das cordas: levanta apoiado nelas
};

/** Tempos e limites do levantar (no UBushidoFighterData). */
USTRUCT(BlueprintType)
struct FBushidoGetUpSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tempos", meta = (ClampMin = "0.05"))
	float TurningTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tempos", meta = (ClampMin = "0.05"))
	float BaseTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tempos", meta = (ClampMin = "0.05"))
	float RisingTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tempos", meta = (ClampMin = "0"))
	float UnsteadyTime = 0.6f;

	/** Tempo extra (fracao) com a cabeca no limite (dano na cabeca = consciencia maxima). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificadores", meta = (ClampMin = "0"))
	float GroggySlowdown = 1.0f;

	/** Tempo extra (fracao) com uma perna no limite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificadores", meta = (ClampMin = "0"))
	float LegSlowdown = 0.5f;

	/** Tempo extra (fracao) sem stamina nenhuma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificadores", meta = (ClampMin = "0"))
	float ExhaustedSlowdown = 0.5f;

	/** Grogue a partir disto (0..1) tropeca ao subir e volta para a base uma vez. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificadores", meta = (ClampMin = "0", ClampMax = "1"))
	float StumbleGroggy = 0.85f;

	/** Grogue a partir disto (0..1) e perto das cordas: levanta apoiado nelas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0", ClampMax = "1"))
	float RopesGroggy = 0.5f;

	/** Distancia (cm) da corda para usar as cordas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0"))
	float RopesDistance = 120.f;

	/** Velocidade de andar enquanto instavel (fracao). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modificadores", meta = (ClampMin = "0", ClampMax = "1"))
	float UnsteadySpeed = 0.5f;
};

/** Estado do lutador no inicio do levantar (todos 0..1). */
struct FBushidoGetUpInput
{
	EBushidoBodyOrientation Orientation = EBushidoBodyOrientation::FaceUp;
	float Groggy = 0.f;
	float LegLeft = 0.f;
	float LegRight = 0.f;
	float Stamina = 1.f;
	float DistanceToRopes = TNumericLimits<float>::Max();
};

struct FBushidoGetUpStep
{
	EBushidoGetUpPhase Phase = EBushidoGetUpPhase::None;
	float Duration = 0.f;
};

struct FBushidoGetUpPlan
{
	EBushidoGetUpStyle Style = EBushidoGetUpStyle::TechnicalStandUp;
	TArray<FBushidoGetUpStep> Steps;
	/** Perna que sustenta a subida: +1 direita, -1 esquerda (a menos machucada). */
	int32 SupportSide = 1;
	bool bStumbles = false;

	float TotalTime() const;
	/** Tempo ate sair do chao (fim da ultima Base). */
	float TimeOnGround() const;
};

/** Regras puras do levantar (sem mundo, testaveis). */
struct BUSHIDOGP_API FBushidoGetUpRules
{
	static FBushidoGetUpPlan Plan(const FBushidoGetUpInput& Input, const FBushidoGetUpSettings& Settings);

	/** A fase ainda conta como caido (vale tiro de meta e pisao)? */
	static bool CountsAsDowned(EBushidoGetUpPhase Phase);

	/** Pode dar pedalada nesta fase/estilo? (deitado/sentado na base de costas) */
	static bool CanUpkick(EBushidoGetUpPhase Phase, EBushidoGetUpStyle Style);
};
