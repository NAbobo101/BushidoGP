#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "BushidoDamageEffect.generated.h"

/** Efeito instantaneo: IncomingDamage += SetByCaller.Damage. A regiao vai como dynamic asset tag (Damage.Region.*). */
UCLASS()
class BUSHIDOGP_API UBushidoDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UBushidoDamageEffect();
};
