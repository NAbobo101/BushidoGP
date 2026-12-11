#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Combat/BushidoCombatTypes.h"
#include "Combat/BushidoFallTypes.h"
#include "Combat/BushidoGetUpTypes.h"
#include "BushidoFightScenario.generated.h"

class ABushidoFighter;
class UBushidoFighterData;

/**
 * Cenario de luta: posicoes, estado inicial, linha do tempo de acoes e verificacoes.
 * O mesmo asset roda no teste automatico (Bushido.Scenario.<nome>) e no PIE (bushido.Scenario <nome>).
 */

UENUM(BlueprintType)
enum class EBushidoScenarioAction : uint8
{
	Button,		// aperta o botao de um golpe (caminho do controle: contexto + buffer)
	Strike,		// golpe exato (sem contexto)
	GuardHigh,
	GuardLow,
	GuardOff,
	Approach,	// anda ate ficar a Value cm do corpo do oponente (max 3 s)
	KnockDown,	// derruba com o perfil de dano do passo
	Face,		// vira para o oponente na hora
	WalkTo		// anda ate (TargetX, TargetY) no ringue por ate Value s (padrao 3); pode empurrar as cordas
};

UENUM(BlueprintType)
enum class EBushidoScenarioCheck : uint8
{
	HealthBelow,
	HealthAbove,
	Downed,
	NotDowned,
	KnockedOut,
	GetUpPhase,		// EnumValue = EBushidoGetUpPhase
	GetUpStyle,		// EnumValue = EBushidoGetUpStyle
	FallKind,		// EnumValue = EBushidoFallKind
	Turtle,
	StaminaBelow,
	PelvisBelow,	// altura do quadril (osso, cm acima da lona) < Value: o visual acompanha a regra
	PelvisAbove,
	DazeBelow,
	DazeAbove,
	AgainstRopes,
	NotAgainstRopes,
	RopeDistanceAbove	// distancia (cm) do centro do lutador ate a linha das cordas > Value (negativo = passou da linha)
};

UENUM(BlueprintType)
enum class EBushidoScenarioCamera : uint8
{
	Behind,		// camera normal do jogo
	Side,		// de lado, aberta (os dois lutadores)
	Close		// de lado, perto do corpo do oponente (chao)
};

USTRUCT(BlueprintType)
struct FBushidoScenarioFighter
{
	GENERATED_BODY()

	/** Vazio: o DataAsset que o mundo ja usa (PIE) ou o padrao (teste). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	TSoftObjectPtr<UBushidoFighterData> Data;

	/** Posicao no ringue (cm, a partir do centro). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	FVector2D Position = FVector2D::ZeroVector;

	/** Consciencia inicial (< 0 = cheia). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	float Health = -1.f;

	/** Stamina inicial (< 0 = cheia). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	float Stamina = -1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano acumulado")
	float HeadDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano acumulado")
	float BodyDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano acumulado")
	float LegLeftDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano acumulado")
	float LegRightDamage = 0.f;

	/** Atordoamento inicial (0..1), como se tivesse acabado de levar o golpe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dano acumulado", meta = (ClampMin = "0", ClampMax = "1"))
	float Daze = 0.f;

	/** Lutador controlado pela IA (UBushidoFighterBrain). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	bool bAI = false;

	/** Comeca caido (queda pelo dano acumulado acima). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cenario")
	bool bStartDowned = false;
};

USTRUCT(BlueprintType)
struct FBushidoScenarioStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float Time = 0.f;

	/** 0 = A, 1 = B. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo", meta = (ClampMin = "0", ClampMax = "1"))
	int32 Fighter = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	EBushidoScenarioAction Action = EBushidoScenarioAction::Button;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	EBushidoStrikeType Strike = EBushidoStrikeType::Jab;

	/** Approach: distancia (cm). KnockDown: ignorado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float Value = 0.f;

	/** WalkTo: destino no ringue (cm a partir do centro). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float TargetX = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float TargetY = 0.f;

	/** KnockDown: perfil de dano da queda. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float DamageHead = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float DamageBody = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float DamageLegLeft = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passo")
	float DamageLegRight = 0.f;
};

USTRUCT(BlueprintType)
struct FBushidoScenarioExpect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao")
	float Time = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao", meta = (ClampMin = "0", ClampMax = "1"))
	int32 Fighter = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao")
	EBushidoScenarioCheck Check = EBushidoScenarioCheck::Downed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao")
	float Value = 0.f;

	/** Valor do enum para GetUpPhase/GetUpStyle/FallKind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao")
	int32 EnumValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Verificacao")
	FString Description;
};

UCLASS(BlueprintType)
class BUSHIDOGP_API UBushidoFightScenario : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	FString Title;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario", meta = (MultiLine = true))
	FString Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	FBushidoScenarioFighter A;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	FBushidoScenarioFighter B;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	TArray<FBushidoScenarioStep> Steps;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	TArray<FBushidoScenarioExpect> Expects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario", meta = (ClampMin = "0.1"))
	float Duration = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	EBushidoScenarioCamera Camera = EBushidoScenarioCamera::Side;

	/** Usa os DataAssets reais (malha, animacao, fisica) tambem no teste automatico. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	bool bUseRealContent = true;

	/**
	 * Problema conhecido (ex.: falta animacao): as verificacoes que falham viram aviso no teste, nao erro.
	 * Diga qual item do BACKLOG resolve.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cenario")
	FString KnownIssue;
};

/** Resultado de uma verificacao. */
struct FBushidoScenarioResult
{
	FString Message;
	bool bPassed = false;
};

/** Executa um cenario sobre dois lutadores ja no mundo (teste ou PIE). Avance com Update(tempo desde o inicio). */
class BUSHIDOGP_API FBushidoScenarioRunner
{
public:
	FBushidoScenarioRunner(const UBushidoFightScenario* InScenario, ABushidoFighter* InA, ABushidoFighter* InB, const FVector& InRingCenter);

	/** Posiciona e aplica o estado inicial. */
	void Setup();

	/** Executa passos e verificacoes ate Elapsed. Retorna true enquanto o cenario nao acabou. */
	bool Update(float Elapsed);

	const TArray<FBushidoScenarioResult>& GetResults() const { return Results; }
	bool AllPassed() const;

	/** Descricao legivel de uma verificacao (para log e relatorio). */
	static FString Describe(const FBushidoScenarioExpect& Expect);

private:
	ABushidoFighter* Get(int32 Index) const { return Index == 0 ? A : B; }
	void Apply(const FBushidoScenarioFighter& Setup, ABushidoFighter* Fighter, const ABushidoFighter* Other) const;
	void Run(const FBushidoScenarioStep& Step);
	FBushidoScenarioResult Evaluate(const FBushidoScenarioExpect& Expect) const;

	const UBushidoFightScenario* Scenario = nullptr;
	ABushidoFighter* A = nullptr;
	ABushidoFighter* B = nullptr;
	FVector RingCenter = FVector::ZeroVector;
	int32 NextStep = 0;
	int32 NextExpect = 0;
	TArray<int32> StepOrder;
	TArray<int32> ExpectOrder;
	TArray<FBushidoScenarioResult> Results;
	/** WalkTo em andamento. */
	int32 Walking = INDEX_NONE;
	FVector WalkTarget = FVector::ZeroVector;
	float WalkUntil = 0.f;
	/** Approach em andamento: lutador e distancia alvo. */
	int32 Approaching = INDEX_NONE;
	float ApproachDistance = 0.f;
	float ApproachUntil = 0.f;
};
