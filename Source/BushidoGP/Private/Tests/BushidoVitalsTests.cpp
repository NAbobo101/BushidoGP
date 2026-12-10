#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/BushidoStaminaCostEffect.h"
#include "Core/BushidoGameplayTags.h"
#include "Fighters/BushidoVitalsAttributeSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoVitalsStaminaClampTest, "Bushido.Vitals.StaminaClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBushidoVitalsStaminaClampTest::RunTest(const FString& Parameters)
{
	UBushidoVitalsAttributeSet* Set = NewObject<UBushidoVitalsAttributeSet>();
	Set->InitMaxStamina(100.f);

	float Value = 150.f;
	Set->PreAttributeChange(UBushidoVitalsAttributeSet::GetStaminaAttribute(), Value);
	TestEqual(TEXT("Stamina acima do maximo e limitada ao maximo"), Value, 100.f);

	Value = -5.f;
	Set->PreAttributeChange(UBushidoVitalsAttributeSet::GetStaminaAttribute(), Value);
	TestEqual(TEXT("Stamina negativa vira zero"), Value, 0.f);

	Value = 42.f;
	Set->PreAttributeChange(UBushidoVitalsAttributeSet::GetStaminaAttribute(), Value);
	TestEqual(TEXT("Valor valido nao muda"), Value, 42.f);

	Value = 0.f;
	Set->PreAttributeChange(UBushidoVitalsAttributeSet::GetMaxStaminaAttribute(), Value);
	TestEqual(TEXT("MaxStamina nunca fica abaixo de 1"), Value, 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoVitalsStaminaRegenTest, "Bushido.Vitals.StaminaRegen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBushidoVitalsStaminaRegenTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Recupera rate*dt"), UBushidoVitalsAttributeSet::ComputeStaminaRegen(50.f, 100.f, 12.f, 1.f), 62.f);
	TestEqual(TEXT("Nao passa do maximo"), UBushidoVitalsAttributeSet::ComputeStaminaRegen(95.f, 100.f, 12.f, 1.f), 100.f);
	TestEqual(TEXT("Delta negativo nao muda"), UBushidoVitalsAttributeSet::ComputeStaminaRegen(50.f, 100.f, 12.f, -1.f), 50.f);
	TestEqual(TEXT("Taxa negativa nao drena"), UBushidoVitalsAttributeSet::ComputeStaminaRegen(50.f, 100.f, -3.f, 1.f), 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoStaminaCostEffectTest, "Bushido.Combat.StaminaCostEffect",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBushidoStaminaCostEffectTest::RunTest(const FString& Parameters)
{
	const UBushidoStaminaCostEffect* Effect = GetDefault<UBushidoStaminaCostEffect>();
	TestEqual(TEXT("Efeito instantaneo"), Effect->DurationPolicy, EGameplayEffectDurationType::Instant);
	if (!TestEqual(TEXT("Um modificador"), Effect->Modifiers.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("Modifica Stamina"), Effect->Modifiers[0].Attribute == UBushidoVitalsAttributeSet::GetStaminaAttribute());
	TestTrue(TEXT("Magnitude por SetByCaller.Stamina"),
		Effect->Modifiers[0].ModifierMagnitude.GetSetByCallerFloat().DataTag == BushidoTags::SetByCaller_Stamina);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
