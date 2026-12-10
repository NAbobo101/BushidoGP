#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "BushidoFighter.generated.h"

class UAbilitySystemComponent;
class UBushidoVitalsAttributeSet;
class UBushidoFighterData;
class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
struct FOnAttributeChangeData;

/**
 * Lutador do BUSHIDO GP: ACharacter + GAS.
 * Sempre de frente para o oponente; mover = avancar/recuar/circular em relacao a ele.
 * Visual (malha, AnimBP) vem do Blueprint filho BP_BushidoFighter.
 */
UCLASS()
class BUSHIDOGP_API ABushidoFighter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ABushidoFighter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UBushidoVitalsAttributeSet* GetVitals() const { return Vitals; }

	UFUNCTION(BlueprintCallable, Category = "Bushido")
	void SetOpponent(ABushidoFighter* NewOpponent);

	UFUNCTION(BlueprintPure, Category = "Bushido")
	ABushidoFighter* GetOpponent() const { return Opponent.Get(); }

	UFUNCTION(BlueprintPure, Category = "Bushido")
	bool IsGuarding() const;

	/** Troca o arquetipo. Chamar antes do BeginPlay (spawn adiado) para valer nos atributos. */
	void SetFighterData(UBushidoFighterData* NewData) { FighterData = NewData; }
	const UBushidoFighterData* GetDataOrDefault() const;

	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|GAS")
	TObjectPtr<UBushidoVitalsAttributeSet> Vitals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Dados do arquetipo. Sem ele, usa os valores padrao do UBushidoFighterData e concede o golpe generico. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido")
	TObjectPtr<UBushidoFighterData> FighterData;

	/** Velocidade (graus/s aprox.) com que o lutador gira para encarar o oponente. */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Movimento", meta = (ClampMin = "0"))
	float FaceOpponentInterpSpeed = 10.f;

	/** Input: se vazios, sao criados em tempo de execucao com o mapeamento padrao (greybox). */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	TObjectPtr<UInputMappingContext> InputMapping;
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	TObjectPtr<UInputAction> GuardHighAction;
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	TObjectPtr<UInputAction> GuardLowAction;
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	TObjectPtr<UInputAction> StrikeAction;

private:
	void InitializeAbilitySystem();
	void BuildDefaultInputIfNeeded();
	void RefreshMoveSpeed();
	void TickStaminaRegen();
	void OnStaminaChanged(const FOnAttributeChangeData& Data);

	void Input_Move(const FInputActionValue& Value);
	void Input_GuardHighStarted();
	void Input_GuardHighCompleted();
	void Input_GuardLowStarted();
	void Input_GuardLowCompleted();
	void Input_Strike();

	void SetGuardTag(const FGameplayTag& Tag, bool bEnabled);
	void ApplyVisuals();

	TWeakObjectPtr<ABushidoFighter> Opponent;
	FTimerHandle StaminaRegenTimer;
	double LastStaminaSpendTime = -1000.0;
	bool bAbilitySystemInitialized = false;

	/** Passo fixo da recuperacao de stamina (determinismo para o rollback futuro). */
	static constexpr float StaminaRegenStep = 1.f / 20.f;
};
