#pragma once

#include "CoreMinimal.h"
#include "BushidoMatchRules.generated.h"

/** Regras da luta (GDD: rounds 10/5/5, cartao amarelo por passividade, julgamento global, reset de centro). */
USTRUCT(BlueprintType)
struct FBushidoMatchSettings
{
	GENERATED_BODY()

	/** Duracao de cada round em segundos (padrao 10/5/5 min). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Relogio")
	TArray<float> RoundLengths = { 600.f, 300.f, 300.f };

	/** Intervalo entre rounds (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Relogio", meta = (ClampMin = "0"))
	float IntervalLength = 120.f;

	/** Tempo acelerado (opcao do GDD): 1 = real, 10 = dez vezes mais rapido. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Relogio", meta = (ClampMin = "0.1"))
	float TimeScale = 1.f;

	// ---------------- cartao amarelo
	/** Segundos sem atacar (nem ser atacado) ate o medidor de passividade comecar a subir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cartao amarelo", meta = (ClampMin = "0"))
	float PassivityGrace = 8.f;

	/** Quanto o medidor sobe por segundo de passividade e quanto cai por golpe lancado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cartao amarelo", meta = (ClampMin = "0"))
	float PassivityRise = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cartao amarelo", meta = (ClampMin = "0"))
	float PassivityDropPerStrike = 0.25f;

	/** Advertencias verbais antes do cartao (cada vez que o medidor enche). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cartao amarelo", meta = (ClampMin = "0"))
	int32 WarningsBeforeCard = 1;

	// ---------------- julgamento global
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Julgamento")
	float WeightDamage = 1.f;

	/** Chegar perto de encerrar (derrubar, deixar grogue) vale mais que volume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Julgamento")
	float WeightKnockdown = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Julgamento")
	float WeightNearFinish = 15.f;

	/** Iniciativa: por golpe lancado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Julgamento")
	float WeightInitiative = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Julgamento")
	float YellowCardPenalty = 20.f;

	// ---------------- reset de centro
	/** Segundos travados nas cordas sem golpe ate o arbitro levar ao centro. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arbitro", meta = (ClampMin = "0"))
	float RopeStallTime = 5.f;
};

/** Estado do relogio. */
struct FBushidoClockState
{
	int32 Round = 0;			// 0-based
	float TimeLeft = 0.f;		// no round ou no intervalo
	bool bInterval = false;
	bool bFinished = false;
};

/** Relogio assimetrico (puro). */
struct BUSHIDOGP_API FBushidoMatchClock
{
	static FBushidoClockState Start(const FBushidoMatchSettings& S);
	/** Avanca DeltaSeconds de tempo real (TimeScale aplicado). bOutRoundEnded/bOutRoundStarted indicam transicoes. */
	static FBushidoClockState Advance(const FBushidoClockState& State, float DeltaSeconds, const FBushidoMatchSettings& S,
		bool& bOutRoundEnded, bool& bOutRoundStarted);
	/** "R1 09:58" / "INTERVALO 01:30" / "FIM". */
	static FString Describe(const FBushidoClockState& State);
};

/** Estatisticas de um lutador para os juizes. */
struct FBushidoFightStats
{
	float DamageDealt = 0.f;		// dano que passou (cabeca pesa mais)
	int32 Knockdowns = 0;			// derrubou o oponente
	int32 NearFinishes = 0;			// deixou o oponente grogue (atordoamento alto) / quase nocaute
	int32 StrikesThrown = 0;
	int32 YellowCards = 0;
	int32 Warnings = 0;
	float Passivity = 0.f;			// 0..1
	float SinceAction = 0.f;		// segundos desde o ultimo golpe lancado ou recebido
};

struct FBushidoDecision
{
	int32 Winner = 0;	// 0 = A, 1 = B
	float ScoreA = 0.f;
	float ScoreB = 0.f;
	FString Reason;
};

/** Regras puras do arbitro e dos juizes. */
struct BUSHIDOGP_API FBushidoRefereeRules
{
	/** Atualiza o medidor de passividade. Retorna: 0 nada, 1 advertencia, 2 cartao amarelo. */
	static int32 TickPassivity(FBushidoFightStats& Stats, float DeltaSeconds, const FBushidoMatchSettings& S);

	/** Golpe lancado: zera o tempo parado e desce o medidor. */
	static void OnStrikeThrown(FBushidoFightStats& Stats, const FBushidoMatchSettings& S);

	static float Score(const FBushidoFightStats& Stats, const FBushidoMatchSettings& S);

	/** Julgamento global (sem 10-9): sempre ha vencedor; empate exato -> quem teve mais iniciativa, depois mais dano. */
	static FBushidoDecision Decide(const FBushidoFightStats& A, const FBushidoFightStats& B, const FBushidoMatchSettings& S);

	/** Reset de centro: leva os dois para o centro mantendo a posicao de um em relacao ao outro. */
	static void ResetToCenter(const FVector2D& A, const FVector2D& B, const FVector2D& Center, FVector2D& OutA, FVector2D& OutB);
};
