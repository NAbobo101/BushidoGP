#pragma once

#include "CoreMinimal.h"
#include "Combat/BushidoCombatTypes.h"

class UInputAction;
class UInputMappingContext;

/**
 * Buffer de comando: um golpe apertado enquanto outro ainda esta acontecendo fica guardado
 * por uma janela curta e sai assim que o lutador fica livre. Essencial no controle,
 * onde o jogador aperta antes da hora com o polegar.
 */
struct BUSHIDOGP_API FBushidoInputBuffer
{
	void Push(EBushidoStrikeType Type, double Now);
	/** Retira o golpe guardado se ainda estiver dentro da janela (o golpe vencido e descartado). */
	bool Consume(double Now, double Window, EBushidoStrikeType& OutType);
	void Clear() { bHasPending = false; }
	bool HasPending() const { return bHasPending; }

private:
	EBushidoStrikeType Pending = EBushidoStrikeType::Jab;
	double PressedAt = 0.0;
	bool bHasPending = false;
};

/** Regras puras de entrada (sem mundo, testaveis). */
struct BUSHIDOGP_API FBushidoInputRules
{
	/**
	 * Botao contextual: com o oponente caido, chute baixo vira pisao, chute no corpo vira tiro de meta e soco vira
	 * soco de cima no caido;
	 * estando caido, qualquer chute vira pedalada. Assim o controle cobre os 8 golpes com 5 botoes.
	 */
	static EBushidoStrikeType ResolveContextualStrike(EBushidoStrikeType Requested, bool bSelfDowned, bool bOpponentDowned);

	/**
	 * Variacao com modificador (guarda alta segurada; ADR 0009): jab -> gancho, direto -> uppercut,
	 * joelhada -> cotovelada, chute no corpo -> chute alto. Sem modificador (ou outro botao), devolve o pedido.
	 */
	static EBushidoStrikeType ResolveVariant(EBushidoStrikeType Requested, bool bModifier);

	/** Intensidade (0..1) da vibracao de um acerto. Bloqueado vibra menos. */
	static float HitRumbleIntensity(float Damage, bool bBlocked);
};

/** Mapeamento padrao (controle primeiro, teclado como alternativa). Criado em tempo de execucao. */
struct BUSHIDOGP_API FBushidoDefaultInput
{
	UInputMappingContext* Mapping = nullptr;
	UInputAction* Move = nullptr;
	UInputAction* GuardHigh = nullptr;
	UInputAction* GuardLow = nullptr;
	TMap<EBushidoStrikeType, UInputAction*> Strikes;

	/** StickDeadZone: zona morta radial do analogico esquerdo (0..1). */
	static FBushidoDefaultInput Build(UObject* Outer, float StickDeadZone);
};
