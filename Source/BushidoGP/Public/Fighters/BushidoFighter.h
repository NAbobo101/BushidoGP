#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Combat/BushidoCombatTypes.h"
#include "BushidoFighter.generated.h"

class UAbilitySystemComponent;
class UBushidoVitalsAttributeSet;
class UBushidoFighterData;
class UCameraComponent;
class USpringArmComponent;
class USkeletalMeshComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE_OneParam(FBushidoFighterEvent, class ABushidoFighter* /*Fighter*/);

/**
 * Lutador do BUSHIDO GP: ACharacter + GAS.
 * Sempre de frente para o oponente; mover = avancar/recuar/circular em relacao a ele.
 * A malha do Manny roda a animacao; com MetaHuman configurado, ela fica invisivel e o MetaHuman copia a pose por retarget.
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

	UFUNCTION(BlueprintPure, Category = "Bushido")
	bool IsDowned() const;

	UFUNCTION(BlueprintPure, Category = "Bushido")
	bool IsKnockedOut() const;

	/** Troca o arquetipo. Chamar antes do BeginPlay (spawn adiado) para valer nos atributos. */
	void SetFighterData(UBushidoFighterData* NewData) { FighterData = NewData; }
	const UBushidoFighterData* GetDataOrDefault() const;

	/** Tenta usar um golpe (mesma via do input). */
	UFUNCTION(BlueprintCallable, Category = "Bushido")
	bool TryStrike(EBushidoStrikeType Type);

	/** Ponto de impacto do golpe: osso da malha animada ou, sem malha, a frente da capsula. */
	FVector GetStrikePoint(const FBushidoStrikeSpec& Spec) const;

	/** Recebe um golpe que ja acertou: aplica guarda, dano, perda de stamina e reacao. */
	FBushidoHitOutcome ReceiveHit(ABushidoFighter* Attacker, const FBushidoStrikeSpec& Spec);

	/** Derruba o lutador (knockdown). Levanta sozinho depois de FighterData->DownedDuration. */
	void EnterDowned();

	/** Levanta do chao recuperando parte da consciencia. */
	void GetUp();

	static FGameplayTag GetStrikeTag(EBushidoStrikeType Type);

	/** Disparado quando o lutador e nocauteado (Health zerada estando caido). */
	FBushidoFighterEvent OnKnockedOut;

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

	/** Corpo e rosto MetaHuman (vazios se o FighterData nao definir MetaHuman). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|Visual")
	TObjectPtr<USkeletalMeshComponent> MetaHumanBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|Visual")
	TObjectPtr<USkeletalMeshComponent> MetaHumanFace;

	/** Dados do arquetipo. Sem ele, usa os valores padrao do UBushidoFighterData e concede todos os golpes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido")
	TObjectPtr<UBushidoFighterData> FighterData;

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
	TMap<EBushidoStrikeType, TObjectPtr<UInputAction>> StrikeActions;

private:
	void InitializeAbilitySystem();
	void BuildDefaultInputIfNeeded();
	void RefreshMoveSpeed();
	void TickStaminaRegen();
	void OnStaminaChanged(const FOnAttributeChangeData& Data);
	void OnHealthChanged(const FOnAttributeChangeData& Data);
	void ApplyVisuals();
	void PlayReaction(const TSoftObjectPtr<class UAnimMontage>& Montage, float PlayRate = 1.f);

	void Input_Move(const FInputActionValue& Value);
	void Input_GuardHighStarted();
	void Input_GuardHighCompleted();
	void Input_GuardLowStarted();
	void Input_GuardLowCompleted();
	void Input_Strike(EBushidoStrikeType Type);

	void SetGuardTag(const FGameplayTag& Tag, bool bEnabled);
	void SetLooseTag(const FGameplayTag& Tag, bool bEnabled);

	TWeakObjectPtr<ABushidoFighter> Opponent;
	FTimerHandle StaminaRegenTimer;
	FTimerHandle GetUpTimer;
	double LastStaminaSpendTime = -1000.0;
	bool bAbilitySystemInitialized = false;

	/** Passo fixo da recuperacao de stamina (determinismo para o rollback futuro). */
	static constexpr float StaminaRegenStep = 1.f / 20.f;
};
