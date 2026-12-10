#pragma once

#include "CoreMinimal.h"
#include "Combat/BushidoGameplayAbility.h"
#include "BushidoGA_Strike.generated.h"

class UAnimMontage;

/**
 * Golpe generico (greybox): gasta stamina e toca uma montagem, se houver.
 * Hitbox e dano entram na Fase 1b (AnimNotifyState + traces).
 */
UCLASS()
class BUSHIDOGP_API UBushidoGA_Strike : public UBushidoGameplayAbility
{
	GENERATED_BODY()

public:
	UBushidoGA_Strike();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido|Golpe")
	TObjectPtr<UAnimMontage> Montage;

	/** Duracao usada quando nao ha montagem (greybox). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido|Golpe", meta = (ClampMin = "0"))
	float FallbackDuration = 0.35f;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	UFUNCTION()
	void OnStrikeFinished();

	UFUNCTION()
	void OnStrikeInterrupted();

	FTimerHandle FallbackTimer;
};
