#include "Combat/BushidoGA_Strike.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Engine/World.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoFighterData.h"
#include "TimerManager.h"

namespace
{
	FBushidoStrikeSpec MakeSpec(float Stamina, float Damage, const FGameplayTag& Region, FName Bone, float Reach,
		float ActiveStart, float ActiveEnd, float Recovery, float Radius = 14.f, float FallbackHeight = 50.f)
	{
		FBushidoStrikeSpec S;
		S.StaminaCost = Stamina;
		S.Damage = Damage;
		S.Region = Region;
		S.HitBone = Bone;
		S.Reach = Reach;
		S.ActiveStart = ActiveStart;
		S.ActiveEnd = ActiveEnd;
		S.Recovery = Recovery;
		S.HitRadius = Radius;
		S.FallbackHeight = FallbackHeight;
		return S;
	}
}

UBushidoGA_Strike::UBushidoGA_Strike()
{
	ActivationBlockedTags.AddTag(BushidoTags::State_Stunned);
	ActivationBlockedTags.AddTag(BushidoTags::State_KnockedOut);
	ActivationBlockedTags.AddTag(BushidoTags::State_GetUp_Rising);
	ActivationBlockedTags.AddTag(BushidoTags::State_RoundBreak);
	// Um golpe por vez (tags nativas, sem busca por nome durante o carregamento do modulo).
	for (const FGameplayTag& Tag : { FGameplayTag(BushidoTags::Ability_Strike_Punch_Jab), FGameplayTag(BushidoTags::Ability_Strike_Punch_Cross),
		FGameplayTag(BushidoTags::Ability_Strike_Kick_Body), FGameplayTag(BushidoTags::Ability_Strike_Kick_Leg), FGameplayTag(BushidoTags::Ability_Strike_Knee),
		FGameplayTag(BushidoTags::Ability_Strike_SoccerKick), FGameplayTag(BushidoTags::Ability_Strike_Stomp), FGameplayTag(BushidoTags::Ability_Defense_Upkick),
		FGameplayTag(BushidoTags::Ability_Strike_Punch_Hook), FGameplayTag(BushidoTags::Ability_Strike_Punch_Uppercut),
		FGameplayTag(BushidoTags::Ability_Strike_Elbow), FGameplayTag(BushidoTags::Ability_Strike_Kick_High),
		FGameplayTag(BushidoTags::Ability_Strike_GroundPunch) })
	{
		BlockAbilitiesWithTag.AddTag(Tag);
	}
}

FBushidoStrikeSpec UBushidoGA_Strike::GetSpecFor(const ABushidoFighter* Fighter) const
{
	if (Fighter)
	{
		if (const FBushidoStrikeSpec* Override = Fighter->GetDataOrDefault()->StrikeOverrides.Find(StrikeType))
		{
			return *Override;
		}
	}
	return DefaultSpec;
}

float UBushidoGA_Strike::GetStaminaCost(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const ABushidoFighter* Fighter = ActorInfo ? Cast<ABushidoFighter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return GetSpecFor(Fighter).StaminaCost;
}

bool UBushidoGA_Strike::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const ABushidoFighter* Fighter = ActorInfo ? Cast<ABushidoFighter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (!Fighter)
	{
		return false;
	}
	const FBushidoStrikeSpec Spec = GetSpecFor(Fighter);

	// Caido: so a pedalada (e so deitado ou sentado na base). Em pe: tudo menos a pedalada.
	if (Spec.bOnlyWhileDowned != Fighter->IsDowned() || (Spec.bOnlyWhileDowned && !Fighter->CanUpkickNow()))
	{
		return false;
	}
	if (Spec.bTargetMustBeDowned)
	{
		const ABushidoFighter* Opp = Fighter->GetOpponent();
		const float MaxDistance = Spec.Reach + 120.f;
		if (!Opp || !Opp->IsDowned() || FVector::Dist2D(Opp->GetBodyLocation(), Fighter->GetActorLocation()) > MaxDistance)
		{
			return false;
		}
	}
	return true;
}

void UBushidoGA_Strike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ABushidoFighter* Fighter = Cast<ABushidoFighter>(GetAvatarActorFromActorInfo());
	ActiveSpec = GetSpecFor(Fighter);
	bHasHit = false;
	if (Fighter)
	{
		Fighter->NotifyStrikeThrown();
	}
	if (Fighter)
	{
		// Grogue: o golpe sai mais lento (tempos de jogo maiores, animacao mais lenta na mesma proporcao).
		const float Slow = Fighter->GetStrikeTimeMultiplier();
		ActiveSpec.ActiveStart *= Slow;
		ActiveSpec.ActiveEnd *= Slow;
		ActiveSpec.Recovery *= Slow;
		ActiveSpec.MontagePlayRate /= Slow;
	}

	UE_LOG(LogBushido, Log, TEXT("%s: %s (custo %.1f, dano %.1f)"), *GetNameSafe(Fighter), *UEnum::GetValueAsString(StrikeType),
		ActiveSpec.StaminaCost, ActiveSpec.Damage);

	UWorld* World = GetWorld();
	if (World)
	{
		ActiveEndTime = World->GetTimeSeconds() + ActiveSpec.ActiveEnd;
		World->GetTimerManager().SetTimer(ActiveStartTimer, this, &UBushidoGA_Strike::BeginActiveWindow, FMath::Max(ActiveSpec.ActiveStart, 0.001f), false);
	}

	// A ability dura o frame data (ativo + recuperacao); a montagem e cortada ao fim (bStopWhenAbilityEnds).
	if (World)
	{
		const float Total = FMath::Max(ActiveSpec.ActiveEnd + ActiveSpec.Recovery, 0.05f);
		World->GetTimerManager().SetTimer(FallbackTimer, this, &UBushidoGA_Strike::OnStrikeFinished, Total, false);
	}

	UAnimMontage* MontageToPlay = Fighter ? Fighter->GetDataOrDefault()->GetStrikeMontage(StrikeType).LoadSynchronous() : nullptr;
	const bool bHasAnimInstance = Fighter && Fighter->GetMesh() && Fighter->GetMesh()->GetAnimInstance();
	if (MontageToPlay && bHasAnimInstance)
	{
		UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageToPlay,
			ActiveSpec.MontagePlayRate, NAME_None, true, 1.f, ActiveSpec.MontageStartTime);
		Task->OnInterrupted.AddDynamic(this, &UBushidoGA_Strike::OnStrikeInterrupted);
		Task->OnCancelled.AddDynamic(this, &UBushidoGA_Strike::OnStrikeInterrupted);
		Task->ReadyForActivation();
	}
	else if (!World)
	{
		OnStrikeFinished();
	}
}

void UBushidoGA_Strike::BeginActiveWindow()
{
	if (UWorld* World = GetWorld())
	{
		TickHit();
		World->GetTimerManager().SetTimer(HitTimer, this, &UBushidoGA_Strike::TickHit, HitStep, true);
	}
}

void UBushidoGA_Strike::TickHit()
{
	UWorld* World = GetWorld();
	ABushidoFighter* Fighter = Cast<ABushidoFighter>(GetAvatarActorFromActorInfo());
	if (!World || !Fighter || bHasHit || World->GetTimeSeconds() > ActiveEndTime + KINDA_SMALL_NUMBER)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(HitTimer);
		}
		return;
	}

	ABushidoFighter* Opp = Fighter->GetOpponent();
	if (!Opp || Opp->IsKnockedOut() || !FBushidoCombatRules::CanHitTarget(ActiveSpec, Opp->IsDowned()))
	{
		return;
	}
	if (Opp->GetHurtGap(Fighter->GetStrikePoint(ActiveSpec), ActiveSpec.HitRadius) <= 0.f)
	{
		bHasHit = true;
		World->GetTimerManager().ClearTimer(HitTimer);
		Opp->ReceiveHit(Fighter, ActiveSpec);
	}
}

void UBushidoGA_Strike::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ActiveStartTimer);
		World->GetTimerManager().ClearTimer(HitTimer);
		World->GetTimerManager().ClearTimer(FallbackTimer);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UBushidoGA_Strike::OnStrikeFinished()
{
	if (IsActive())
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
	}
}

void UBushidoGA_Strike::OnStrikeInterrupted()
{
	if (IsActive())
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, true);
	}
}

// ---------------------------------------------------------------- golpes (frame data padrao do greybox)

#define BUSHIDO_STRIKE_CTOR(Class, Type, Tag, ...) \
	Class::Class() \
	{ \
		StrikeType = EBushidoStrikeType::Type; \
		DefaultSpec = MakeSpec(__VA_ARGS__); \
		DefaultSpec.bTargetMustBeDowned = (StrikeType == EBushidoStrikeType::SoccerKick || StrikeType == EBushidoStrikeType::Stomp \
			|| StrikeType == EBushidoStrikeType::GroundPunch); \
		DefaultSpec.bOnlyWhileDowned = (StrikeType == EBushidoStrikeType::Upkick); \
		DefaultSpec.Trajectory = BushidoDefaultTrajectory(StrikeType); \
		SetAssetTags(FGameplayTagContainer(Tag)); \
	}

//                                       stamina dano  regiao                         osso         alcance ini   fim   recup  raio  altura
BUSHIDO_STRIKE_CTOR(UBushidoGA_Jab,        Jab,        BushidoTags::Ability_Strike_Punch_Jab,  8.f,  5.f, BushidoTags::Damage_Region_Head, TEXT("hand_l"), 70.f, 0.10f, 0.22f, 0.18f, 14.f, 55.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Cross,      Cross,      BushidoTags::Ability_Strike_Punch_Cross, 12.f, 9.f, BushidoTags::Damage_Region_Head, TEXT("hand_r"), 75.f, 0.16f, 0.30f, 0.25f, 14.f, 55.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_BodyKick,   BodyKick,   BushidoTags::Ability_Strike_Kick_Body,  16.f, 11.f, BushidoTags::Damage_Region_Body, TEXT("foot_r"), 95.f, 0.25f, 0.42f, 0.35f, 18.f, 10.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_LegKick,    LegKick,    BushidoTags::Ability_Strike_Kick_Leg,   12.f, 7.f, BushidoTags::Damage_Region_Leg,  TEXT("foot_r"), 90.f, 0.22f, 0.38f, 0.30f, 18.f, -45.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Knee,       Knee,       BushidoTags::Ability_Strike_Knee,       14.f, 12.f, BushidoTags::Damage_Region_Body, TEXT("calf_r"), 55.f, 0.18f, 0.34f, 0.30f, 18.f, 10.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_SoccerKick, SoccerKick, BushidoTags::Ability_Strike_SoccerKick, 20.f, 18.f, BushidoTags::Damage_Region_Head, TEXT("foot_r"), 95.f, 0.25f, 0.45f, 0.40f, 22.f, -70.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Stomp,      Stomp,      BushidoTags::Ability_Strike_Stomp,      18.f, 14.f, BushidoTags::Damage_Region_Body, TEXT("foot_r"), 60.f, 0.30f, 0.50f, 0.40f, 24.f, -75.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Upkick,     Upkick,     BushidoTags::Ability_Defense_Upkick,    10.f, 8.f, BushidoTags::Damage_Region_Head, TEXT("foot_l"), 90.f, 0.15f, 0.32f, 0.30f, 20.f, -40.f)
// Variacoes (ADR 0009). Gancho/uppercut/cotovelada: curtos, mais dano que o jab, menos alcance. Chute alto: o mais caro.
BUSHIDO_STRIKE_CTOR(UBushidoGA_Hook,       Hook,       BushidoTags::Ability_Strike_Punch_Hook,     11.f, 10.f, BushidoTags::Damage_Region_Head, TEXT("hand_l"), 60.f, 0.16f, 0.30f, 0.28f, 16.f, 55.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Uppercut,   Uppercut,   BushidoTags::Ability_Strike_Punch_Uppercut, 12.f, 11.f, BushidoTags::Damage_Region_Head, TEXT("hand_r"), 50.f, 0.16f, 0.30f, 0.28f, 16.f, 50.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_Elbow,      Elbow,      BushidoTags::Ability_Strike_Elbow,          10.f, 13.f, BushidoTags::Damage_Region_Head, TEXT("lowerarm_r"), 40.f, 0.20f, 0.34f, 0.25f, 16.f, 55.f)
BUSHIDO_STRIKE_CTOR(UBushidoGA_HighKick,   HighKick,   BushidoTags::Ability_Strike_Kick_High,      20.f, 15.f, BushidoTags::Damage_Region_Head, TEXT("foot_l"), 100.f, 0.30f, 0.48f, 0.42f, 20.f, 60.f)
// Soco de cima no caido (ADR 0010): mais barato e fraco que pisao/tiro de meta, mas rapido e repetivel.
BUSHIDO_STRIKE_CTOR(UBushidoGA_GroundPunch, GroundPunch, BushidoTags::Ability_Strike_GroundPunch, 9.f, 8.f, BushidoTags::Damage_Region_Head, TEXT("hand_r"), 65.f, 0.18f, 0.34f, 0.30f, 18.f, -70.f)

#undef BUSHIDO_STRIKE_CTOR
