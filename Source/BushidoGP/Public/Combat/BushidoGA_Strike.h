#pragma once

#include "CoreMinimal.h"
#include "Combat/BushidoGameplayAbility.h"
#include "Combat/BushidoCombatTypes.h"
#include "BushidoGA_Strike.generated.h"

class UAnimMontage;
class ABushidoFighter;

/**
 * Golpe com frame data: gasta stamina, toca a montagem do FighterData e, durante a janela ativa,
 * testa a esfera do osso de impacto contra a capsula do oponente (passo fixo de 1/60 s).
 * Subclasses definem o tipo e o frame data padrao; o FighterData pode sobrescrever (StrikeOverrides).
 */
UCLASS(Abstract)
class BUSHIDOGP_API UBushidoGA_Strike : public UBushidoGameplayAbility
{
	GENERATED_BODY()

public:
	UBushidoGA_Strike();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido|Golpe")
	EBushidoStrikeType StrikeType = EBushidoStrikeType::Jab;

	/** Frame data padrao (greybox). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido|Golpe")
	FBushidoStrikeSpec DefaultSpec;

	/** Spec efetivo para um lutador (aplica StrikeOverrides do FighterData). */
	FBushidoStrikeSpec GetSpecFor(const ABushidoFighter* Fighter) const;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual float GetStaminaCost(const FGameplayAbilityActorInfo* ActorInfo) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Passo fixo do teste de acerto. */
	static constexpr float HitStep = 1.f / 60.f;

private:
	UFUNCTION()
	void OnStrikeFinished();

	UFUNCTION()
	void OnStrikeInterrupted();

	void BeginActiveWindow();
	void TickHit();

	FBushidoStrikeSpec ActiveSpec;
	FTimerHandle ActiveStartTimer;
	FTimerHandle HitTimer;
	FTimerHandle FallbackTimer;
	double ActiveEndTime = 0.0;
	bool bHasHit = false;
};

UCLASS() class BUSHIDOGP_API UBushidoGA_Jab : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Jab(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Cross : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Cross(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_BodyKick : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_BodyKick(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_LegKick : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_LegKick(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Knee : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Knee(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_SoccerKick : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_SoccerKick(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Stomp : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Stomp(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Upkick : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Upkick(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Hook : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Hook(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Uppercut : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Uppercut(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_Elbow : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_Elbow(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_HighKick : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_HighKick(); };
UCLASS() class BUSHIDOGP_API UBushidoGA_GroundPunch : public UBushidoGA_Strike { GENERATED_BODY() public: UBushidoGA_GroundPunch(); };
