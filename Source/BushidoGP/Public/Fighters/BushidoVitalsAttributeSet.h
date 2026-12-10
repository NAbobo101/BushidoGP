#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "BushidoVitalsAttributeSet.generated.h"

#define BUSHIDO_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Vitais do lutador: consciencia (Health) e gas (Stamina).
 * Dano localizado (cabeca/corpo/perna, cortes) fica num AttributeSet proprio na Fase 1b.
 */
UCLASS()
class BUSHIDOGP_API UBushidoVitalsAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBushidoVitalsAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData Health;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData MaxHealth;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData Stamina;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, Stamina)

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData MaxStamina;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, MaxStamina)

	/** Pontos de stamina recuperados por segundo (antes de multiplicadores de guarda/fadiga). */
	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData StaminaRegenRate;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, StaminaRegenRate)

	/** Meta-atributo: dano recebido neste efeito. Convertido em perda de Health + dano por regiao. */
	UPROPERTY(BlueprintReadOnly, Category = "Dano")
	FGameplayAttributeData IncomingDamage;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, IncomingDamage)

	/** Dano acumulado por regiao (persistente no Grand Prix na Fase 4). */
	UPROPERTY(BlueprintReadOnly, Category = "Dano")
	FGameplayAttributeData HeadDamage;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, HeadDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Dano")
	FGameplayAttributeData BodyDamage;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, BodyDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Dano")
	FGameplayAttributeData LegDamage;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, LegDamage)

	/** Atordoamento de agora (0..1): sobe com golpes na cabeca, clareia em pe. Em 1 as pernas cedem. */
	UPROPERTY(BlueprintReadOnly, Category = "Dano")
	FGameplayAttributeData Daze;
	BUSHIDO_ATTRIBUTE_ACCESSORS(UBushidoVitalsAttributeSet, Daze)

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;

	/** Regra pura (testavel): novo valor de stamina apos DeltaSeconds de recuperacao. */
	static float ComputeStaminaRegen(float Current, float Max, float RatePerSecond, float DeltaSeconds);
};
