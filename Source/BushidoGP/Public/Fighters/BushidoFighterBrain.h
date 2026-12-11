#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/BushidoCombatTypes.h"
#include "BushidoFighterBrain.generated.h"

class ABushidoFighter;

/** Estilo/dificuldade da IA (dados). */
USTRUCT(BlueprintType)
struct FBushidoBrainSettings
{
	GENERATED_BODY()

	/** Distancia de luta preferida (centro a centro, cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA", meta = (ClampMin = "60"))
	float PreferredRange = 85.f;

	/** Golpes por segundo quando esta no alcance e com gas (0..2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA", meta = (ClampMin = "0"))
	float Aggression = 0.9f;

	/** Chance de levantar a guarda quando o adversario ataca (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardSkill = 0.5f;

	/** Abaixo desta fracao de stamina recua e defende. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA", meta = (ClampMin = "0", ClampMax = "1"))
	float RestStamina = 0.25f;

	/** Pesos dos golpes em pe: jab, direto, chute baixo, chute no corpo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA")
	FVector4f StrikeWeights = FVector4f(40.f, 25.f, 20.f, 15.f);

	/** Chance de trocar o golpe pela variacao (gancho, uppercut, cotovelada, chute alto) quando esta perto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA", meta = (ClampMin = "0", ClampMax = "1"))
	float VariantChance = 0.3f;

	/** Semente do sorteio (deterministico). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA")
	int32 Seed = 7;
};

/** O que a IA enxerga num instante (montado pelo componente; puro para testes). */
struct FBushidoBrainInput
{
	float Distance = 200.f;
	float Stamina = 1.f;			// 0..1
	bool bOpponentDowned = false;
	bool bOpponentStriking = false;
	bool bAgainstRopes = false;
	bool bSelfDowned = false;
	bool bBusy = false;				// golpeando, levantando, intervalo
	float StrikeRoll = 1.f;			// 0..1 sorteado
	float GuardRoll = 1.f;
	float PickRoll = 0.f;
	float SideRoll = 0.f;
	float Dt = 1.f / 20.f;
};

enum class EBushidoBrainGuard : uint8 { None, High };

struct FBushidoBrainOutput
{
	/** Movimento no espaco do lutador: X frente, Y direita (-1..1). */
	FVector2D Move = FVector2D::ZeroVector;
	EBushidoBrainGuard Guard = EBushidoBrainGuard::None;
	bool bStrike = false;
	EBushidoStrikeType Strike = EBushidoStrikeType::Jab;	// botao (contexto aplicado pelo lutador)
	const TCHAR* Intent = TEXT("");
};

/** Decisao pura da IA (testavel). */
struct BUSHIDOGP_API FBushidoBrainRules
{
	static FBushidoBrainOutput Decide(const FBushidoBrainInput& In, const FBushidoBrainSettings& S);
};

/**
 * Cerebro do lutador controlado pela maquina: decide em passo fixo (1/20 s) e aplica movimento/guarda/botoes
 * pelo mesmo caminho do controle (HandleStrikeInput), com sorteio deterministico.
 */
UCLASS(ClassGroup = (Bushido), meta = (BlueprintSpawnableComponent))
class BUSHIDOGP_API UBushidoFighterBrain : public UActorComponent
{
	GENERATED_BODY()

public:
	UBushidoFighterBrain();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "IA")
	FBushidoBrainSettings Settings;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Decide agora (chamado pelo timer; publico para testes). */
	void Think();

	const FBushidoBrainOutput& GetLastDecision() const { return Last; }

	static constexpr float Step = 1.f / 20.f;

private:
	ABushidoFighter* Fighter() const;
	FRandomStream Random;
	FBushidoBrainOutput Last;
	FTimerHandle ThinkTimer;
	bool bOpponentWasStriking = false;
	bool bGuardThisAttack = false;
};
