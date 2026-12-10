#include "Combat/BushidoDamageEffect.h"
#include "Core/BushidoGameplayTags.h"
#include "Fighters/BushidoVitalsAttributeSet.h"

UBushidoDamageEffect::UBushidoDamageEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = BushidoTags::SetByCaller_Damage;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UBushidoVitalsAttributeSet::GetIncomingDamageAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	Modifiers.Add(Modifier);
}
