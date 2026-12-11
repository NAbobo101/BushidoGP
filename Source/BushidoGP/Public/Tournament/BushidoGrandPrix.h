#pragma once

#include "CoreMinimal.h"
#include "BushidoGrandPrix.generated.h"

/** Grand Prix numa noite (GDD): chave de 8, dano persistente entre lutas, desistencia e luta reserva. */
USTRUCT(BlueprintType)
struct FBushidoGPSettings
{
	GENERATED_BODY()

	/** Fracao do dano acumulado que se recupera entre uma luta e outra (vestiario). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grand Prix", meta = (ClampMin = "0", ClampMax = "1"))
	float RecoveryBetweenBouts = 0.3f;

	/** Dano na cabeca a partir do qual o medico tira o lutador (entra o reserva). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grand Prix", meta = (ClampMin = "0"))
	float WithdrawHeadDamage = 140.f;

	/** Dano numa perna a partir do qual nao volta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grand Prix", meta = (ClampMin = "0"))
	float WithdrawLegDamage = 90.f;
};

/** Estado persistente de um lutador na noite. */
struct FBushidoGPFighter
{
	FString Name;
	float HeadDamage = 0.f;
	float BodyDamage = 0.f;
	float LegLeft = 0.f;
	float LegRight = 0.f;
	int32 Wins = 0;
	bool bEliminated = false;
	bool bWithdrawn = false;
	bool bReserve = false;
};

/** Uma luta da chave. Round: 0 quartas, 1 semifinal, 2 final, -1 luta reserva. */
struct FBushidoGPBout
{
	int32 Round = 0;
	int32 A = INDEX_NONE;
	int32 B = INDEX_NONE;
	int32 Winner = INDEX_NONE;
	FString Method;
};

/** Dano que um lutador levou numa luta (para somar ao persistente). */
struct FBushidoBoutDamage
{
	float Head = 0.f;
	float Body = 0.f;
	float LegLeft = 0.f;
	float LegRight = 0.f;
};

/** Chave do Grand Prix (pura, deterministica). 8 titulares + 2 reservas (que fazem a luta reserva). */
class BUSHIDOGP_API FBushidoGrandPrix
{
public:
	/** Names: 8 titulares (na ordem da chave: 0x1, 2x3, 4x5, 6x7) + ate 2 reservas. */
	void Start(const TArray<FString>& Names, const FBushidoGPSettings& InSettings);

	/** Proxima luta a disputar (INDEX_NONE se acabou). */
	int32 NextBout() const;

	/** Registra o resultado (vencedor 0 = lado A, 1 = lado B) e o dano de cada um. Monta a proxima fase quando completa. */
	void Report(int32 Bout, int32 WinnerSide, const FString& Method, const FBushidoBoutDamage& DamageA, const FBushidoBoutDamage& DamageB);

	const TArray<FBushidoGPFighter>& GetFighters() const { return Fighters; }
	const TArray<FBushidoGPBout>& GetBouts() const { return Bouts; }
	/** Campeao (INDEX_NONE ate a final acabar). */
	int32 Champion() const;

	/** O medico tira? (regra pura) */
	static bool ShouldWithdraw(const FBushidoGPFighter& F, const FBushidoGPSettings& S);
	/** Dano depois da recuperacao do vestiario. */
	static float Recover(float Damage, const FBushidoGPSettings& S) { return Damage * (1.f - S.RecoveryBetweenBouts); }

private:
	void BuildNextRound(int32 Round);
	/** Monta a proxima fase quando a anterior (e a luta reserva, antes das semis) terminou. */
	void TryAdvance();
	/** Substitui um classificado que nao pode lutar pelo reserva disponivel (vencedor da luta reserva primeiro). */
	int32 ReplaceIfUnfit(int32 Index);

	FBushidoGPSettings Settings;
	TArray<FBushidoGPFighter> Fighters;
	TArray<FBushidoGPBout> Bouts;
	int32 ReserveBout = INDEX_NONE;
	bool bReserveUsed = false;
};
