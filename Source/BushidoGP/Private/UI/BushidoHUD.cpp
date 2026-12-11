#include "UI/BushidoHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoFighterData.h"
#include "Fighters/BushidoVitalsAttributeSet.h"
#include "GameFramework/PlayerController.h"
#include "Match/BushidoGameMode.h"
#include "Referee/BushidoReferee.h"

FBushidoHudFighter FBushidoHudModel::BuildFighter(const ABushidoFighter* F, int32 Index, const UBushidoReferee* Referee)
{
	FBushidoHudFighter H;
	if (!F || !F->GetVitals())
	{
		return H;
	}
	const UBushidoVitalsAttributeSet* V = F->GetVitals();
	const FText Display = F->GetDataOrDefault()->DisplayName;
	H.Name = Display.IsEmpty() ? (Index == 0 ? TEXT("JOGADOR") : TEXT("OPONENTE")) : Display.ToString().ToUpper();
	H.Health = V->GetMaxHealth() > 0.f ? FMath::Clamp(V->GetHealth() / V->GetMaxHealth(), 0.f, 1.f) : 0.f;
	H.Stamina = V->GetMaxStamina() > 0.f ? FMath::Clamp(V->GetStamina() / V->GetMaxStamina(), 0.f, 1.f) : 0.f;
	H.Daze = FMath::Clamp(V->GetDaze(), 0.f, 1.f);
	if (Referee)
	{
		H.Warnings = Referee->GetStats(Index).Warnings;
		H.YellowCards = Referee->GetStats(Index).YellowCards;
	}
	H.State = F->IsKnockedOut() ? TEXT("NOCAUTE") : F->IsDowned() ? TEXT("CAIDO") : H.Daze >= 0.6f ? TEXT("GROGUE")
		: H.Stamina < 0.15f ? TEXT("SEM GAS") : TEXT("");
	return H;
}

FBushidoHudModel FBushidoHudModel::Build(const ABushidoFighter* A, const ABushidoFighter* B, const UBushidoReferee* Referee)
{
	FBushidoHudModel M;
	M.A = BuildFighter(A, 0, Referee);
	M.B = BuildFighter(B, 1, Referee);
	if (Referee)
	{
		const FBushidoClockState& C = Referee->GetClock();
		M.Clock = FBushidoMatchClock::Describe(C);
		if (Referee->IsFinished())
		{
			const FBushidoDecision& D = Referee->GetDecision();
			const FString Winner = D.Winner == 0 ? M.A.Name : M.B.Name;
			M.Banner = D.Reason == TEXT("nocaute") ? FString::Printf(TEXT("NOCAUTE!  VENCEDOR: %s"), *Winner)
				: FString::Printf(TEXT("DECISAO DOS JUIZES: %s  (%s)"), *Winner, *D.Reason);
		}
		else if (C.bInterval)
		{
			M.Banner = FString::Printf(TEXT("INTERVALO - ROUND %d A SEGUIR"), C.Round + 2);
		}
	}
	return M;
}

void ABushidoHUD::DrawBar(float X, float Y, float W, float H, float Value, const FLinearColor& Color, bool bFromRight)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
	const float Fill = W * FMath::Clamp(Value, 0.f, 1.f);
	DrawRect(Color, bFromRight ? X + W - Fill : X, Y, Fill, H);
}

void ABushidoHUD::DrawFighter(const FBushidoHudFighter& F, bool bLeft)
{
	const float SW = Canvas->ClipX;
	const float BarW = SW * 0.32f;
	const float X = bLeft ? SW * 0.04f : SW * 0.96f - BarW;
	const float Y = 28.f;
	UFont* Font = GEngine->GetMediumFont();
	float TW = 0.f, TH = 0.f;
	GetTextSize(F.Name, TW, TH, Font);
	DrawText(F.Name, FLinearColor::White, bLeft ? X : X + BarW - TW, Y - TH - 4.f, Font);
	// Consciencia (vermelho) cresce para o centro; stamina (amarelo) embaixo; atordoamento (roxo) fino.
	DrawBar(X, Y, BarW, 18.f, F.Health, FLinearColor(0.85f, 0.1f, 0.08f), !bLeft);
	DrawBar(X, Y + 24.f, BarW, 9.f, F.Stamina, FLinearColor(0.95f, 0.8f, 0.1f), !bLeft);
	if (F.Daze > 0.01f)
	{
		DrawBar(X, Y + 37.f, BarW * 0.5f, 5.f, F.Daze, FLinearColor(0.6f, 0.25f, 0.9f), false);
	}
	// Cartoes e advertencias.
	float CX = bLeft ? X : X + BarW - 16.f;
	for (int32 i = 0; i < F.YellowCards; ++i)
	{
		DrawRect(FLinearColor(1.f, 0.85f, 0.f), CX, Y + 48.f, 12.f, 16.f);
		CX += bLeft ? 16.f : -16.f;
	}
	FString Extra = F.Warnings > 0 ? FString::Printf(TEXT("advertencias %d"), F.Warnings) : FString();
	if (!F.State.IsEmpty())
	{
		Extra = Extra.IsEmpty() ? F.State : F.State + TEXT("   ") + Extra;
	}
	if (!Extra.IsEmpty())
	{
		GetTextSize(Extra, TW, TH, GEngine->GetSmallFont());
		DrawText(Extra, FLinearColor(1.f, 0.9f, 0.6f), bLeft ? CX + 4.f : CX - TW + 12.f, Y + 48.f, GEngine->GetSmallFont());
	}
}

void ABushidoHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}
	const ABushidoFighter* Player = GetOwningPawn() ? Cast<ABushidoFighter>(GetOwningPawn()) : nullptr;
	const ABushidoFighter* Opp = Player ? Player->GetOpponent() : nullptr;
	const ABushidoGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABushidoGameMode>() : nullptr;
	const FBushidoHudModel M = FBushidoHudModel::Build(Player, Opp, GM ? GM->GetReferee() : nullptr);
	if (!Player)
	{
		return;
	}
	DrawFighter(M.A, true);
	if (Opp)
	{
		DrawFighter(M.B, false);
	}
	UFont* Big = GEngine->GetLargeFont();
	float TW = 0.f, TH = 0.f;
	if (!M.Clock.IsEmpty())
	{
		GetTextSize(M.Clock, TW, TH, Big);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), (Canvas->ClipX - TW) * 0.5f - 10.f, 16.f, TW + 20.f, TH + 8.f);
		DrawText(M.Clock, FLinearColor::White, (Canvas->ClipX - TW) * 0.5f, 20.f, Big);
	}
	if (!M.Banner.IsEmpty())
	{
		GetTextSize(M.Banner, TW, TH, Big);
		const float Y = Canvas->ClipY * 0.3f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), 0.f, Y - 12.f, Canvas->ClipX, TH + 24.f);
		DrawText(M.Banner, FLinearColor(1.f, 0.85f, 0.2f), (Canvas->ClipX - TW) * 0.5f, Y, Big);
	}
}
