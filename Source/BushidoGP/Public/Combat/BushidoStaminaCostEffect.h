#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "BushidoStaminaCostEffect.generated.h"

/** Efeito instantaneo que soma SetByCaller.Stamina ao atributo Stamina (passar valor negativo para gastar). */
UCLASS()
class BUSHIDOGP_API UBushidoStaminaCostEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UBushidoStaminaCostEffect();
};
