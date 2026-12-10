#include "Combat/BushidoGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Combat/BushidoStaminaCostEffect.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Fighters/BushidoVitalsAttributeSet.h"

UBushidoGameplayAbility::UBushidoGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UBushidoGameplayAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags))
	{
		return false;
	}
	if (StaminaCost <= 0.f || !ActorInfo || !ActorInfo->AbilitySystemComponent.IsValid())
	{
		return true;
	}
	bool bFound = false;
	const float Current = ActorInfo->AbilitySystemComponent->GetGameplayAttributeValue(UBushidoVitalsAttributeSet::GetStaminaAttribute(), bFound);
	const bool bEnough = bFound && Current >= StaminaCost;
	if (!bEnough)
	{
		UE_LOG(LogBushido, Verbose, TEXT("%s: sem stamina (%.1f < %.1f)"), *GetName(), Current, StaminaCost);
	}
	return bEnough;
}

void UBushidoGameplayAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);

	if (StaminaCost <= 0.f || !HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		return;
	}
	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UBushidoStaminaCostEffect::StaticClass(), GetAbilityLevel(Handle, ActorInfo));
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(BushidoTags::SetByCaller_Stamina, -StaminaCost);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
	}
}
