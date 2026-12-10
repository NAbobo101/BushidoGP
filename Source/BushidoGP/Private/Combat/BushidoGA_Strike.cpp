#include "Combat/BushidoGA_Strike.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Fighters/BushidoFighter.h"
#include "Fighters/BushidoFighterData.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "Engine/World.h"

UBushidoGA_Strike::UBushidoGA_Strike()
{
	StaminaCost = 8.f;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(BushidoTags::Ability_Strike_Punch_Jab);
	SetAssetTags(AssetTagContainer);

	ActivationBlockedTags.AddTag(BushidoTags::State_Stunned);
	ActivationBlockedTags.AddTag(BushidoTags::State_KnockedDown);
}

void UBushidoGA_Strike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UE_LOG(LogBushido, Log, TEXT("%s: golpe (custo %.1f)"), *GetNameSafe(GetAvatarActorFromActorInfo()), StaminaCost);

	UAnimMontage* MontageToPlay = Montage;
	if (!MontageToPlay)
	{
		if (const ABushidoFighter* Fighter = Cast<ABushidoFighter>(GetAvatarActorFromActorInfo()))
		{
			MontageToPlay = Fighter->GetDataOrDefault()->JabMontage.LoadSynchronous();
		}
	}

	if (MontageToPlay)
	{
		UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageToPlay);
		Task->OnCompleted.AddDynamic(this, &UBushidoGA_Strike::OnStrikeFinished);
		Task->OnBlendOut.AddDynamic(this, &UBushidoGA_Strike::OnStrikeFinished);
		Task->OnInterrupted.AddDynamic(this, &UBushidoGA_Strike::OnStrikeInterrupted);
		Task->OnCancelled.AddDynamic(this, &UBushidoGA_Strike::OnStrikeInterrupted);
		Task->ReadyForActivation();
	}
	else if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(FallbackTimer, this, &UBushidoGA_Strike::OnStrikeFinished, FMath::Max(FallbackDuration, 0.01f), false);
	}
	else
	{
		OnStrikeFinished();
	}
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
