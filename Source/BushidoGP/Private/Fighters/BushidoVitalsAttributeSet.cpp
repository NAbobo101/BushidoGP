#include "Fighters/BushidoVitalsAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "Core/BushidoGameplayTags.h"

UBushidoVitalsAttributeSet::UBushidoVitalsAttributeSet()
{
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitStamina(100.f);
	InitMaxStamina(100.f);
	InitStaminaRegenRate(12.f);
}

void UBushidoVitalsAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetMaxStaminaAttribute() || Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.f);
	}
	else if (Attribute == GetStaminaRegenRateAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetDazeAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, 1.f);
	}
}

void UBushidoVitalsAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = FMath::Max(GetIncomingDamage(), 0.f);
		SetIncomingDamage(0.f);
		if (Damage > 0.f)
		{
			SetHealth(FMath::Clamp(GetHealth() - Damage, 0.f, GetMaxHealth()));
			const FGameplayTagContainer& Tags = Data.EffectSpec.GetDynamicAssetTags();
			if (Tags.HasTag(BushidoTags::Damage_Region_Head)) { SetHeadDamage(GetHeadDamage() + Damage); }
			else if (Tags.HasTag(BushidoTags::Damage_Region_Leg)) { SetLegDamage(GetLegDamage() + Damage); }
			else { SetBodyDamage(GetBodyDamage() + Damage); }
		}
		return;
	}

	// Efeitos instantaneos mexem no valor base: garante o mesmo clamp no base.
	if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.f, GetMaxStamina()));
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
}

float UBushidoVitalsAttributeSet::ComputeStaminaRegen(float Current, float Max, float RatePerSecond, float DeltaSeconds)
{
	const float Safe = FMath::Max(Max, 0.f);
	return FMath::Clamp(Current + FMath::Max(RatePerSecond, 0.f) * FMath::Max(DeltaSeconds, 0.f), 0.f, Safe);
}
