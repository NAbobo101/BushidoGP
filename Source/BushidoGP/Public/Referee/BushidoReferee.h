#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Referee/BushidoMatchRules.h"
#include "BushidoReferee.generated.h"

class ABushidoFighter;

DECLARE_MULTICAST_DELEGATE_OneParam(FBushidoDecisionEvent, const FBushidoDecision& /*Decision*/);

/**
 * Arbitro e juizes de uma luta: relogio 10/5/5, advertencia e cartao amarelo por passividade,
 * reset de centro nas cordas, estatisticas e julgamento global. Avance com Tick (passo fixo).
 * Nao depende de GameMode: os testes criam um com dois lutadores.
 */
UCLASS()
class BUSHIDOGP_API UBushidoReferee : public UObject
{
	GENERATED_BODY()

public:
	void Init(ABushidoFighter* InA, ABushidoFighter* InB, const FBushidoMatchSettings& InSettings, const FVector& InRingCenter);
	void Tick(float DeltaSeconds);

	const FBushidoClockState& GetClock() const { return Clock; }
	const FBushidoFightStats& GetStats(int32 Index) const { return Index == 0 ? StatsA : StatsB; }
	bool IsFinished() const { return bFinished; }
	const FBushidoDecision& GetDecision() const { return Decision; }
	int32 GetResets() const { return Resets; }

	/** Disparado quando a luta acaba no tempo (decisao dos juizes). */
	FBushidoDecisionEvent OnDecision;

	/** Passo fixo recomendado. */
	static constexpr float Step = 1.f / 20.f;

private:
	int32 IndexOf(const ABushidoFighter* F) const { return F == A.Get() ? 0 : (F == B.Get() ? 1 : INDEX_NONE); }
	FBushidoFightStats& StatsOf(int32 Index) { return Index == 0 ? StatsA : StatsB; }
	void HandleStrikeThrown(ABushidoFighter* Fighter);
	void HandleHit(ABushidoFighter* Defender, ABushidoFighter* Attacker, float Damage, bool bHead, bool bLeg);
	void HandleDowned(ABushidoFighter* Fighter);
	void HandleKnockedOut(ABushidoFighter* Fighter);
	void ResetToCenter();
	void SetRoundBreak(bool bBreak);

	TWeakObjectPtr<ABushidoFighter> A;
	TWeakObjectPtr<ABushidoFighter> B;
	FBushidoMatchSettings Settings;
	FVector RingCenter = FVector::ZeroVector;
	FBushidoClockState Clock;
	FBushidoFightStats StatsA;
	FBushidoFightStats StatsB;
	FBushidoDecision Decision;
	float RopeStall = 0.f;
	float SinceAnyStrike = 0.f;
	float LastDaze[2] = { 0.f, 0.f };
	int32 Resets = 0;
	bool bFinished = false;
};
