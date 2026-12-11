#include "Referee/BushidoReferee.h"

#include "AbilitySystemComponent.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Engine/Engine.h"
#include "Fighters/BushidoFighter.h"
#include "GameFramework/CharacterMovementComponent.h"

void UBushidoReferee::Init(ABushidoFighter* InA, ABushidoFighter* InB, const FBushidoMatchSettings& InSettings, const FVector& InRingCenter)
{
	A = InA;
	B = InB;
	Settings = InSettings;
	RingCenter = InRingCenter;
	Clock = FBushidoMatchClock::Start(Settings);
	for (ABushidoFighter* F : { InA, InB })
	{
		if (F)
		{
			F->OnStrikeThrown.AddUObject(this, &UBushidoReferee::HandleStrikeThrown);
			F->OnHitReceived.AddUObject(this, &UBushidoReferee::HandleHit);
			F->OnDowned.AddUObject(this, &UBushidoReferee::HandleDowned);
			F->OnKnockedOut.AddUObject(this, &UBushidoReferee::HandleKnockedOut);
		}
	}
	UE_LOG(LogBushido, Log, TEXT("ARBITRO: luta comeca (%d rounds, %s)"), Settings.RoundLengths.Num(), *FBushidoMatchClock::Describe(Clock));
}

void UBushidoReferee::HandleStrikeThrown(ABushidoFighter* Fighter)
{
	const int32 I = IndexOf(Fighter);
	if (I != INDEX_NONE && !bFinished)
	{
		FBushidoRefereeRules::OnStrikeThrown(StatsOf(I), Settings);
		SinceAnyStrike = 0.f;
	}
}

void UBushidoReferee::HandleHit(ABushidoFighter* Defender, ABushidoFighter* Attacker, float Damage, bool bHead, bool bLeg)
{
	const int32 I = IndexOf(Attacker);
	if (I == INDEX_NONE || bFinished)
	{
		return;
	}
	// Cabeca pesa mais para os juizes; perna menos.
	StatsOf(I).DamageDealt += Damage * (bHead ? 1.5f : (bLeg ? 0.8f : 1.f));
	// Quase encerrou: deixou o oponente muito grogue (cruzou 0,8).
	const int32 D = IndexOf(Defender);
	if (D != INDEX_NONE && Defender)
	{
		const float Daze = Defender->GetDaze();
		if (LastDaze[D] < 0.8f && Daze >= 0.8f)
		{
			++StatsOf(I).NearFinishes;
		}
		LastDaze[D] = Daze;
	}
}

void UBushidoReferee::HandleDowned(ABushidoFighter* Fighter)
{
	const int32 I = IndexOf(Fighter);
	if (I != INDEX_NONE && !bFinished)
	{
		++StatsOf(1 - I).Knockdowns;
	}
}

void UBushidoReferee::HandleKnockedOut(ABushidoFighter* Fighter)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	Decision.Winner = 1 - FMath::Max(IndexOf(Fighter), 0);
	Decision.Reason = TEXT("nocaute");
	UE_LOG(LogBushido, Log, TEXT("ARBITRO: nocaute (%s) - vencedor %s"), *FBushidoMatchClock::Describe(Clock), Decision.Winner == 0 ? TEXT("A") : TEXT("B"));
}

void UBushidoReferee::SetRoundBreak(bool bBreak)
{
	for (ABushidoFighter* F : { A.Get(), B.Get() })
	{
		if (F)
		{
			F->SetRoundBreak(bBreak);
		}
	}
}

void UBushidoReferee::ResetToCenter()
{
	ABushidoFighter* FA = A.Get();
	ABushidoFighter* FB = B.Get();
	if (!FA || !FB)
	{
		return;
	}
	FVector2D NewA, NewB;
	FBushidoRefereeRules::ResetToCenter(FVector2D(FA->GetActorLocation()), FVector2D(FB->GetActorLocation()), FVector2D(RingCenter), NewA, NewB);
	FA->SetActorLocation(FVector(NewA.X, NewA.Y, FA->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	FB->SetActorLocation(FVector(NewB.X, NewB.Y, FB->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	FA->GetCharacterMovement()->StopMovementImmediately();
	FB->GetCharacterMovement()->StopMovementImmediately();
	++Resets;
	RopeStall = 0.f;
	UE_LOG(LogBushido, Log, TEXT("ARBITRO: travou nas cordas - reset de centro (mesma posicao relativa)"));
}

void UBushidoReferee::Tick(float DeltaSeconds)
{
	ABushidoFighter* FA = A.Get();
	ABushidoFighter* FB = B.Get();
	if (bFinished || !FA || !FB)
	{
		return;
	}

	bool bRoundEnded = false, bRoundStarted = false;
	Clock = FBushidoMatchClock::Advance(Clock, DeltaSeconds, Settings, bRoundEnded, bRoundStarted);
	if (bRoundEnded)
	{
		UE_LOG(LogBushido, Log, TEXT("ARBITRO: fim do round %d"), Clock.bFinished ? Clock.Round + 1 : Clock.Round + 1);
		SetRoundBreak(!Clock.bFinished);
	}
	if (bRoundStarted)
	{
		UE_LOG(LogBushido, Log, TEXT("ARBITRO: comeca o round %d"), Clock.Round + 1);
		SetRoundBreak(false);
	}
	if (Clock.bFinished)
	{
		bFinished = true;
		SetRoundBreak(true);
		Decision = FBushidoRefereeRules::Decide(StatsA, StatsB, Settings);
		UE_LOG(LogBushido, Log, TEXT("ARBITRO: decisao dos juizes - vencedor %s (%.1f x %.1f): %s"), Decision.Winner == 0 ? TEXT("A") : TEXT("B"),
			Decision.ScoreA, Decision.ScoreB, *Decision.Reason);
		OnDecision.Broadcast(Decision);
		return;
	}
	if (Clock.bInterval)
	{
		return;
	}

	// Passividade: advertencia e cartao amarelo.
	int32 Index = 0;
	for (FBushidoFightStats* S : { &StatsA, &StatsB })
	{
		const int32 Result = FBushidoRefereeRules::TickPassivity(*S, DeltaSeconds, Settings);
		if (Result > 0)
		{
			const TCHAR* Who = Index == 0 ? TEXT("A") : TEXT("B");
			UE_LOG(LogBushido, Log, TEXT("ARBITRO: %s %s por passividade"), Result == 2 ? TEXT("CARTAO AMARELO para") : TEXT("advertencia para"), Who);
#if !UE_BUILD_SHIPPING
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, FString::Printf(TEXT("%s %s"), Result == 2 ? TEXT("CARTAO AMARELO:") : TEXT("Advertencia:"), Who));
			}
#endif
		}
		++Index;
	}

	// Reset de centro: alguem travado nas cordas sem ninguem golpear.
	SinceAnyStrike += DeltaSeconds;
	const bool bOnRopes = FA->IsAgainstRopes() || FB->IsAgainstRopes();
	RopeStall = bOnRopes && SinceAnyStrike > 1.f ? RopeStall + DeltaSeconds : 0.f;
	if (RopeStall >= Settings.RopeStallTime && !FA->IsDowned() && !FB->IsDowned())
	{
		ResetToCenter();
	}

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), Step * 2.f, FColor::White,
			FString::Printf(TEXT("%s   |   cartoes A %d  B %d   |   juizes A %.0f  B %.0f"), *FBushidoMatchClock::Describe(Clock),
				StatsA.YellowCards, StatsB.YellowCards, FBushidoRefereeRules::Score(StatsA, Settings), FBushidoRefereeRules::Score(StatsB, Settings)));
	}
#endif
}
