#include "Fighters/BushidoFighterBrain.h"

#include "AbilitySystemComponent.h"
#include "Core/BushidoGameplayTags.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoVitalsAttributeSet.h"
#include "Input/BushidoInputTypes.h"
#include "TimerManager.h"

FBushidoBrainOutput FBushidoBrainRules::Decide(const FBushidoBrainInput& In, const FBushidoBrainSettings& S)
{
	FBushidoBrainOutput Out;
	if (In.bSelfDowned)
	{
		// No chao: pedalada se o adversario chega perto (qualquer chute vira pedalada).
		if (In.Distance < S.PreferredRange + 20.f && In.StrikeRoll < 0.5f)
		{
			Out.bStrike = true;
			Out.Strike = EBushidoStrikeType::LegKick;
		}
		Out.Intent = TEXT("caido");
		return Out;
	}
	if (In.bOpponentDowned)
	{
		// Finaliza: chega no corpo e chuta (com o oponente caido o botao vira pisao/tiro de meta).
		Out.Move.X = In.Distance > 65.f ? 1.f : 0.f;
		if (In.Distance <= 80.f && !In.bBusy && In.Stamina > 0.2f)
		{
			Out.bStrike = true;
			// Botoes do jogador: chute baixo (pisao), chute no corpo (tiro de meta) ou soco (soco de cima; ADR 0010).
			Out.Strike = In.PickRoll < 0.4f ? EBushidoStrikeType::LegKick
				: In.PickRoll < 0.75f ? EBushidoStrikeType::BodyKick : EBushidoStrikeType::Jab;
		}
		Out.Intent = TEXT("finalizar no chao");
		return Out;
	}
	if (In.bOpponentStriking && In.GuardRoll < S.GuardSkill)
	{
		Out.Guard = EBushidoBrainGuard::High;
		Out.Move.X = -0.4f;
		Out.Intent = TEXT("defender");
		return Out;
	}
	if (In.Stamina < S.RestStamina)
	{
		Out.Guard = EBushidoBrainGuard::High;
		Out.Move.X = In.Distance < S.PreferredRange + 60.f ? -1.f : 0.f;
		Out.Move.Y = In.bAgainstRopes ? (In.SideRoll < 0.5f ? -1.f : 1.f) : 0.f;
		Out.Intent = TEXT("recuperar o gas");
		return Out;
	}
	if (In.bAgainstRopes)
	{
		Out.Move = FVector2D(0.6f, In.SideRoll < 0.5f ? -1.f : 1.f);
		Out.Intent = TEXT("sair das cordas");
	}
	else if (In.Distance > S.PreferredRange + 15.f)
	{
		Out.Move.X = 1.f;
		Out.Intent = TEXT("encurtar");
	}
	else if (In.Distance < S.PreferredRange - 20.f)
	{
		Out.Move.X = -0.6f;
		Out.Intent = TEXT("abrir distancia");
	}
	else
	{
		Out.Move.Y = In.SideRoll < 0.5f ? -0.3f : 0.3f; // circula
		Out.Intent = TEXT("circular");
	}

	// Golpeia no alcance, na taxa da agressividade.
	if (!In.bBusy && In.Distance <= S.PreferredRange + 25.f && In.StrikeRoll < S.Aggression * In.Dt)
	{
		const float Total = S.StrikeWeights.X + S.StrikeWeights.Y + S.StrikeWeights.Z + S.StrikeWeights.W;
		const float Pick = In.PickRoll * FMath::Max(Total, KINDA_SMALL_NUMBER);
		Out.bStrike = true;
		Out.Strike = Pick < S.StrikeWeights.X ? EBushidoStrikeType::Jab
			: Pick < S.StrikeWeights.X + S.StrikeWeights.Y ? EBushidoStrikeType::Cross
			: Pick < S.StrikeWeights.X + S.StrikeWeights.Y + S.StrikeWeights.Z ? EBushidoStrikeType::LegKick
			: EBushidoStrikeType::BodyKick;
		// Perto do oponente, as vezes troca pela variacao (mesmo caminho do jogador com a guarda alta segurada).
		// Usa a parte fracionaria do mesmo sorteio para nao mudar a sequencia aleatoria (lutas reproduziveis).
		const bool bClose = In.Distance < S.PreferredRange;
		if (bClose && FMath::Frac(In.PickRoll * 7.f) < S.VariantChance)
		{
			Out.Strike = FBushidoInputRules::ResolveVariant(Out.Strike == EBushidoStrikeType::LegKick ? EBushidoStrikeType::Knee : Out.Strike, true);
		}
		Out.Intent = TEXT("atacar");
	}
	return Out;
}

UBushidoFighterBrain::UBushidoFighterBrain()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ABushidoFighter* UBushidoFighterBrain::Fighter() const
{
	return Cast<ABushidoFighter>(GetOwner());
}

void UBushidoFighterBrain::BeginPlay()
{
	Super::BeginPlay();
	Random.Initialize(Settings.Seed);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ThinkTimer, this, &UBushidoFighterBrain::Think, Step, true);
	}
}

void UBushidoFighterBrain::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ThinkTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UBushidoFighterBrain::Think()
{
	ABushidoFighter* F = Fighter();
	ABushidoFighter* Opp = F ? F->GetOpponent() : nullptr;
	if (!F || !Opp || F->IsKnockedOut() || !F->GetVitals())
	{
		Last = FBushidoBrainOutput();
		return;
	}
	const UAbilitySystemComponent* ASC = F->GetAbilitySystemComponent();
	FBushidoBrainInput In;
	In.Distance = FVector::Dist2D(F->GetActorLocation(), Opp->GetBodyLocation());
	In.Stamina = F->GetVitals()->GetMaxStamina() > 0.f ? F->GetVitals()->GetStamina() / F->GetVitals()->GetMaxStamina() : 1.f;
	In.bOpponentDowned = Opp->IsDowned();
	In.bSelfDowned = F->IsDowned();
	In.bAgainstRopes = F->IsAgainstRopes();
	In.bOpponentStriking = Opp->IsStrikingNow();
	In.bBusy = F->IsStrikingNow() || F->GetGetUpPhase() != EBushidoGetUpPhase::None
		|| (ASC && ASC->HasMatchingGameplayTag(BushidoTags::State_RoundBreak));
	In.StrikeRoll = Random.FRand();
	In.PickRoll = Random.FRand();
	In.SideRoll = Random.FRand();
	// A decisao de defender e uma por ataque do adversario (nao a cada passo).
	if (In.bOpponentStriking && !bOpponentWasStriking)
	{
		bGuardThisAttack = Random.FRand() < Settings.GuardSkill;
	}
	bOpponentWasStriking = In.bOpponentStriking;
	In.GuardRoll = bGuardThisAttack ? 0.f : 1.f;
	In.Dt = Step;

	Last = FBushidoBrainRules::Decide(In, Settings);
	F->SetGuard(Last.Guard == EBushidoBrainGuard::High, false);
	if (Last.bStrike)
	{
		F->HandleStrikeInput(Last.Strike);
	}
}

void UBushidoFighterBrain::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ABushidoFighter* F = Fighter();
	if (F && !Last.Move.IsNearlyZero())
	{
		F->ApplyMoveInput(Last.Move);
	}
}
