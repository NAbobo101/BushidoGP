#include "Match/BushidoFightScenario.h"

#include "AbilitySystemComponent.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoVitalsAttributeSet.h"
#include "Match/BushidoGameMode.h"
#include "Fighters/BushidoFighterBrain.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

FBushidoScenarioRunner::FBushidoScenarioRunner(const UBushidoFightScenario* InScenario, ABushidoFighter* InA, ABushidoFighter* InB, const FVector& InRingCenter)
	: Scenario(InScenario), A(InA), B(InB), RingCenter(InRingCenter)
{
	if (Scenario)
	{
		for (int32 i = 0; i < Scenario->Steps.Num(); ++i) { StepOrder.Add(i); }
		for (int32 i = 0; i < Scenario->Expects.Num(); ++i) { ExpectOrder.Add(i); }
		StepOrder.StableSort([this](int32 X, int32 Y) { return Scenario->Steps[X].Time < Scenario->Steps[Y].Time; });
		ExpectOrder.StableSort([this](int32 X, int32 Y) { return Scenario->Expects[X].Time < Scenario->Expects[Y].Time; });
	}
}

void FBushidoScenarioRunner::Apply(const FBushidoScenarioFighter& S, ABushidoFighter* Fighter, const ABushidoFighter* Other) const
{
	if (!Fighter)
	{
		return;
	}
	UAbilitySystemComponent* ASC = Fighter->GetAbilitySystemComponent();
	const UBushidoVitalsAttributeSet* V = Fighter->GetVitals();
	if (S.Health >= 0.f)
	{
		ASC->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), S.Health);
	}
	if (S.Stamina >= 0.f)
	{
		ASC->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), S.Stamina);
	}
	ASC->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHeadDamageAttribute(), S.HeadDamage);
	ASC->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetBodyDamageAttribute(), S.BodyDamage);
	Fighter->SetLegDamage(S.LegLeftDamage, S.LegRightDamage);
	UBushidoFighterBrain* Brain = Fighter->FindComponentByClass<UBushidoFighterBrain>();
	if (S.bAI && !Brain)
	{
		Brain = NewObject<UBushidoFighterBrain>(Fighter, TEXT("Brain"));
		Brain->RegisterComponent();
	}
	else if (!S.bAI && Brain)
	{
		Brain->DestroyComponent();
	}
	Fighter->SetDaze(S.Daze);
	(void)V;
	(void)Other;
}

void FBushidoScenarioRunner::Setup()
{
	if (!Scenario || !A || !B)
	{
		return;
	}
	A->ResetForScenario();
	B->ResetForScenario();
	auto Place = [this](ABushidoFighter* F, const FVector2D& Pos, const FVector2D& OtherPos)
	{
		const FVector Loc(RingCenter.X + Pos.X, RingCenter.Y + Pos.Y, F->GetActorLocation().Z);
		const FRotator Facing = FVector(OtherPos.X - Pos.X, OtherPos.Y - Pos.Y, 0.f).Rotation();
		F->SetActorLocationAndRotation(Loc, Facing, false, nullptr, ETeleportType::TeleportPhysics);
		F->GetCharacterMovement()->StopMovementImmediately();
	};
	Place(A, Scenario->A.Position, Scenario->B.Position);
	Place(B, Scenario->B.Position, Scenario->A.Position);
	Apply(Scenario->A, A, B);
	Apply(Scenario->B, B, A);
	if (Scenario->A.bStartDowned)
	{
		A->EnterDowned();
	}
	if (Scenario->B.bStartDowned)
	{
		B->EnterDowned();
	}
	UE_LOG(LogBushido, Log, TEXT("CENARIO %s: %s"), *Scenario->GetName(), *Scenario->Title);
}

void FBushidoScenarioRunner::Run(const FBushidoScenarioStep& Step)
{
	ABushidoFighter* F = Get(Step.Fighter);
	if (!F)
	{
		return;
	}
	switch (Step.Action)
	{
	case EBushidoScenarioAction::Button: F->HandleStrikeInput(Step.Strike); break;
	case EBushidoScenarioAction::Strike: F->TryStrike(Step.Strike); break;
	case EBushidoScenarioAction::GuardHigh: F->SetGuard(true, false); break;
	case EBushidoScenarioAction::GuardLow: F->SetGuard(false, true); break;
	case EBushidoScenarioAction::GuardOff: F->SetGuard(false, false); break;
	case EBushidoScenarioAction::Approach:
		Approaching = Step.Fighter;
		ApproachDistance = Step.Value;
		ApproachUntil = Step.Time + 3.f;
		break;
	case EBushidoScenarioAction::KnockDown:
	{
		FBushidoDamageProfile P;
		P.Head = Step.DamageHead; P.Body = Step.DamageBody; P.LegLeft = Step.DamageLegLeft; P.LegRight = Step.DamageLegRight;
		F->SetLegDamage(P.LegLeft, P.LegRight);
		F->EnterDownedWithProfile(P);
		break;
	}
	case EBushidoScenarioAction::WalkTo:
		Walking = Step.Fighter;
		WalkTarget = FVector(RingCenter.X + Step.TargetX, RingCenter.Y + Step.TargetY, 0.f);
		WalkUntil = Step.Time + (Step.Value > 0.f ? Step.Value : 3.f);
		break;
	case EBushidoScenarioAction::Face:
		if (const ABushidoFighter* O = F->GetOpponent())
		{
			F->SetActorRotation((O->GetBodyLocation() - F->GetActorLocation()).GetSafeNormal2D().Rotation());
		}
		break;
	}
}

bool FBushidoScenarioRunner::Update(float Elapsed)
{
	if (!Scenario || !A || !B)
	{
		return false;
	}
	while (NextStep < StepOrder.Num() && Scenario->Steps[StepOrder[NextStep]].Time <= Elapsed + KINDA_SMALL_NUMBER)
	{
		Run(Scenario->Steps[StepOrder[NextStep++]]);
	}
	if (Walking != INDEX_NONE)
	{
		ABushidoFighter* F = Get(Walking);
		const FVector To = F ? FVector(WalkTarget.X, WalkTarget.Y, F->GetActorLocation().Z) - F->GetActorLocation() : FVector::ZeroVector;
		if (!F || Elapsed > WalkUntil || To.Size2D() < 10.f)
		{
			Walking = INDEX_NONE;
		}
		else
		{
			F->AddMovementInput(To.GetSafeNormal2D(), 1.f);
		}
	}
	if (Approaching != INDEX_NONE)
	{
		ABushidoFighter* F = Get(Approaching);
		const ABushidoFighter* O = F ? F->GetOpponent() : nullptr;
		if (!F || !O || Elapsed > ApproachUntil || FVector::Dist2D(F->GetActorLocation(), O->GetBodyLocation()) <= ApproachDistance)
		{
			Approaching = INDEX_NONE;
		}
		else
		{
			F->AddMovementInput((O->GetBodyLocation() - F->GetActorLocation()).GetSafeNormal2D(), 1.f);
		}
	}
	// Num quadro longo o timer do lutador pode rodar depois deste Update: sincroniza antes de conferir.
	A->SyncDownedState();
	B->SyncDownedState();
	while (NextExpect < ExpectOrder.Num() && Scenario->Expects[ExpectOrder[NextExpect]].Time <= Elapsed + KINDA_SMALL_NUMBER)
	{
		const FBushidoScenarioExpect& E = Scenario->Expects[ExpectOrder[NextExpect++]];
		FBushidoScenarioResult R = Evaluate(E);
		UE_LOG(LogBushido, Log, TEXT("CENARIO %s [%.2f s] %s: %s"), *Scenario->GetName(), E.Time, R.bPassed ? TEXT("OK") : TEXT("FALHOU"), *R.Message);
		Results.Add(MoveTemp(R));
	}
	return Elapsed < Scenario->Duration;
}

bool FBushidoScenarioRunner::AllPassed() const
{
	for (const FBushidoScenarioResult& R : Results)
	{
		if (!R.bPassed)
		{
			return false;
		}
	}
	return true;
}

FString FBushidoScenarioRunner::Describe(const FBushidoScenarioExpect& E)
{
	if (!E.Description.IsEmpty())
	{
		return E.Description;
	}
	const TCHAR* Who = E.Fighter == 0 ? TEXT("A") : TEXT("B");
	return FString::Printf(TEXT("%s %s %.1f/%d"), Who, *UEnum::GetValueAsString(E.Check), E.Value, E.EnumValue);
}

FBushidoScenarioResult FBushidoScenarioRunner::Evaluate(const FBushidoScenarioExpect& E) const
{
	FBushidoScenarioResult R;
	const ABushidoFighter* F = Get(E.Fighter);
	if (!F || !F->GetVitals())
	{
		R.Message = TEXT("lutador ausente");
		return R;
	}
	const UBushidoVitalsAttributeSet* V = F->GetVitals();
	FString Seen;
	switch (E.Check)
	{
	case EBushidoScenarioCheck::HealthBelow: R.bPassed = V->GetHealth() < E.Value; Seen = FString::Printf(TEXT("consciencia %.1f"), V->GetHealth()); break;
	case EBushidoScenarioCheck::HealthAbove: R.bPassed = V->GetHealth() > E.Value; Seen = FString::Printf(TEXT("consciencia %.1f"), V->GetHealth()); break;
	case EBushidoScenarioCheck::StaminaBelow: R.bPassed = V->GetStamina() < E.Value; Seen = FString::Printf(TEXT("stamina %.1f"), V->GetStamina()); break;
	case EBushidoScenarioCheck::PelvisBelow:
	case EBushidoScenarioCheck::PelvisAbove:
	{
		const USkeletalMeshComponent* Mesh = F->GetMesh();
		const float Canvas = F->GetActorLocation().Z - F->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float H = Mesh && Mesh->DoesSocketExist(TEXT("pelvis")) ? Mesh->GetSocketLocation(TEXT("pelvis")).Z - Canvas : -1.f;
		R.bPassed = H >= 0.f && (E.Check == EBushidoScenarioCheck::PelvisBelow ? H < E.Value : H > E.Value);
		Seen = FString::Printf(TEXT("quadril a %.0f cm da lona, fase %s"), H, *UEnum::GetValueAsString(F->GetGetUpPhase()));
		break;
	}
	case EBushidoScenarioCheck::DazeBelow: R.bPassed = F->GetDaze() < E.Value; Seen = FString::Printf(TEXT("atordoamento %.2f"), F->GetDaze()); break;
	case EBushidoScenarioCheck::DazeAbove: R.bPassed = F->GetDaze() > E.Value; Seen = FString::Printf(TEXT("atordoamento %.2f"), F->GetDaze()); break;
	case EBushidoScenarioCheck::AgainstRopes: R.bPassed = F->IsAgainstRopes(); break;
	case EBushidoScenarioCheck::NotAgainstRopes: R.bPassed = !F->IsAgainstRopes(); break;
	case EBushidoScenarioCheck::RopeDistanceAbove:
	{
		const FVector D = F->GetActorLocation() - RingCenter;
		const float ToLine = GetDefault<ABushidoGameMode>()->GetRingHalfSize() - FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y));
		R.bPassed = ToLine > E.Value;
		Seen = FString::Printf(TEXT("centro a %.1f cm da linha das cordas"), ToLine);
		break;
	}
	case EBushidoScenarioCheck::Downed: R.bPassed = F->IsDowned(); break;
	case EBushidoScenarioCheck::NotDowned: R.bPassed = !F->IsDowned(); break;
	case EBushidoScenarioCheck::KnockedOut: R.bPassed = F->IsKnockedOut(); break;
	case EBushidoScenarioCheck::Turtle: R.bPassed = F->GetAbilitySystemComponent()->HasMatchingGameplayTag(BushidoTags::State_TurtlePosition); break;
	case EBushidoScenarioCheck::GetUpPhase:
		R.bPassed = static_cast<int32>(F->GetGetUpPhase()) == E.EnumValue;
		Seen = UEnum::GetValueAsString(F->GetGetUpPhase());
		break;
	case EBushidoScenarioCheck::GetUpStyle:
		R.bPassed = F->GetGetUpPhase() != EBushidoGetUpPhase::None && static_cast<int32>(F->GetGetUpPlan().Style) == E.EnumValue;
		Seen = UEnum::GetValueAsString(F->GetGetUpPlan().Style);
		break;
	case EBushidoScenarioCheck::FallKind:
		R.bPassed = static_cast<int32>(F->GetFallPlan().Kind) == E.EnumValue;
		Seen = UEnum::GetValueAsString(F->GetFallPlan().Kind);
		break;
	}
	if (Seen.IsEmpty())
	{
		Seen = FString::Printf(TEXT("caido=%d nocaute=%d fase=%s"), F->IsDowned() ? 1 : 0, F->IsKnockedOut() ? 1 : 0, *UEnum::GetValueAsString(F->GetGetUpPhase()));
	}
	R.Message = FString::Printf(TEXT("%s (visto: %s)"), *Describe(E), *Seen);
	return R;
}
