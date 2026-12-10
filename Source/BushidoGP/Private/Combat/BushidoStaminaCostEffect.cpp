#include "Combat/BushidoStaminaCostEffect.h"
#include "Core/BushidoGameplayTags.h"
#include "Fighters/BushidoVitalsAttributeSet.h"

UBushidoStaminaCostEffect::UBushidoStaminaCostEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = BushidoTags::SetByCaller_Stamina;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UBushidoVitalsAttributeSet::GetStaminaAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	Modifiers.Add(Modifier);
}
