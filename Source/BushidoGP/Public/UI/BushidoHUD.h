#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BushidoHUD.generated.h"

class ABushidoFighter;
class UBushidoReferee;

/** O que o HUD mostra de um lutador (0..1 nas barras). */
struct FBushidoHudFighter
{
	FString Name;
	float Health = 1.f;
	float Stamina = 1.f;
	float Daze = 0.f;
	int32 Warnings = 0;
	int32 YellowCards = 0;
	FString State;		// "CAIDO", "NOCAUTE", "GROGUE", "SEM GAS", ""
};

/** Modelo do HUD (puro, testavel): relogio, dois lutadores e faixa central. */
struct BUSHIDOGP_API FBushidoHudModel
{
	FString Clock;
	FBushidoHudFighter A;
	FBushidoHudFighter B;
	FString Banner;		// intervalo / nocaute / decisao

	static FBushidoHudModel Build(const ABushidoFighter* A, const ABushidoFighter* B, const UBushidoReferee* Referee);
	static FBushidoHudFighter BuildFighter(const ABushidoFighter* F, int32 Index, const UBushidoReferee* Referee);
};

/** HUD da luta em C++ (canvas). Lado esquerdo = jogador, direito = oponente. */
UCLASS()
class BUSHIDOGP_API ABushidoHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawFighter(const FBushidoHudFighter& F, bool bLeft);
	void DrawBar(float X, float Y, float W, float H, float Value, const FLinearColor& Color, bool bFromRight);
};
