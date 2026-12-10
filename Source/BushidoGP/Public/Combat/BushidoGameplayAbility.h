#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "BushidoGameplayAbility.generated.h"

/**
 * Base de todas as abilities do BUSHIDO GP.
 * Custo de stamina e verificado/aplicado pelo GAS (CheckCost/ApplyCost) via UBushidoStaminaCostEffect.
 */
UCLASS(Abstract)
class BUSHIDOGP_API UBushidoGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UBushidoGameplayAbility();

	/** Stamina gasta ao confirmar (CommitAbility). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido|Custo", meta = (ClampMin = "0"))
	float StaminaCost = 0.f;

	/** Custo efetivo (subclasses podem ler do FighterData). */
	virtual float GetStaminaCost(const FGameplayAbilityActorInfo* ActorInfo) const { return StaminaCost; }

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;
};
