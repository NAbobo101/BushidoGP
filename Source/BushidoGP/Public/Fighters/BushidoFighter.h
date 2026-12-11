#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Combat/BushidoCombatTypes.h"
#include "Input/BushidoInputTypes.h"
#include "Combat/BushidoFallTypes.h"
#include "Combat/BushidoGetUpTypes.h"
#include "Combat/BushidoReactionTypes.h"
#include "BushidoFighter.generated.h"

class UAbilitySystemComponent;
class UBushidoVitalsAttributeSet;
class UBushidoFighterData;
class UCameraComponent;
class USpringArmComponent;
class USkeletalMeshComponent;
class UInputAction;
class UPhysicalAnimationComponent;
class UInputMappingContext;
struct FInputActionValue;
struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE_OneParam(FBushidoFighterEvent, class ABushidoFighter* /*Fighter*/);
DECLARE_MULTICAST_DELEGATE_FiveParams(FBushidoHitEvent, class ABushidoFighter* /*Defender*/, class ABushidoFighter* /*Attacker*/, float /*Damage*/, bool /*bHead*/, bool /*bLeg*/);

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

	/** Tenta usar um golpe exatamente como pedido (sem contexto nem buffer). */
	UFUNCTION(BlueprintCallable, Category = "Bushido")
	bool TryStrike(EBushidoStrikeType Type);

	/**
	 * Caminho do botao: resolve o golpe contextual (pisao/tiro de meta/pedalada) e, se o lutador
	 * estiver ocupado com outro golpe, guarda o comando no buffer. Retorna true se o golpe saiu agora.
	 */
	bool HandleStrikeInput(EBushidoStrikeType Type);

	/** Ponto de impacto do golpe: osso da malha animada ou, sem malha, a frente da capsula. */
	FVector GetStrikePoint(const FBushidoStrikeSpec& Spec) const;

	/**
	 * Folga (cm) entre a esfera de um golpe e a area de acerto deste lutador; <= 0 = acertou.
	 * Em pe: a capsula. Caido: o corpo de referencia deitado na direcao da queda (deterministico, ADR 0003).
	 */
	float GetHurtGap(const FVector& Point, float Radius) const;

	/** Onde o corpo esta: o quadril do corpo de referencia quando caido, senao o ator. */
	FVector GetBodyLocation() const;

	/** Corpo de referencia deitado (pes e cabeca, na lona). So vale caido. */
	void GetDownedBody(FVector& OutFeet, FVector& OutHead) const;

	/** Dano acumulado que decide a queda (cabeca, corpo, perna esquerda/direita, empurrao do ultimo golpe). */
	FBushidoDamageProfile GetDamageProfile() const;

	/** Encostado nas cordas agora. */
	bool IsAgainstRopes() const;

	/** Atordoamento de agora (0..1). */
	float GetDaze() const;
	/** Define o atordoamento como se tivesse acabado de levar um golpe na cabeca (cenarios e testes). */
	void SetDaze(float Value);
	/** Multiplicador dos tempos dos golpes pelo atordoamento (>= 1). */
	float GetStrikeTimeMultiplier() const;

	/** Grand Prix: entra na luta com o dano que trouxe das anteriores (cabeca, corpo, pernas). */
	void ApplyPersistentDamage(float Head, float Body, float LegLeft, float LegRight);

	/** Dano acumulado em cada perna (cenarios e testes). */
	void SetLegDamage(float Left, float Right) { LegDamageLeft = Left; LegDamageRight = Right; }

	/** Liga/desliga a guarda como o botao faria. */
	void SetGuard(bool bHigh, bool bLow);

	/** Atualiza ja o estado do chao (fase do levantar) para o tempo atual. Idempotente. */
	void SyncDownedState() { if (IsDowned() || GetUpPhase != EBushidoGetUpPhase::None) { TickDownedState(); } }

	/** Volta ao estado de inicio de luta (em pe, sem fisica, vitais cheios, dano zerado). Para cenarios. */
	void ResetForScenario();

	/** Derruba usando um perfil de dano dado (testes e demonstracao). */
	void EnterDownedWithProfile(const FBushidoDamageProfile& Profile);

	const FBushidoFallPlan& GetFallPlan() const { return FallPlan; }
	const FBushidoGetUpPlan& GetGetUpPlan() const { return GetUpPlan; }
	EBushidoGetUpPhase GetGetUpPhase() const { return GetUpPhase; }
	bool CanUpkickNow() const { return IsDowned() && FBushidoGetUpRules::CanUpkick(GetUpPhase, GetUpPlan.Style); }
	/** Deterministico: a orientacao vem do plano de queda (frente = de brucos), nao da fisica. */
	EBushidoBodyOrientation GetDownedOrientation() const;
	bool IsRagdolling() const { return bRagdoll; }
	/** Reacao ao golpe (pose por regras, ADR 0008): inicia uma reacao e recua Push * KnockbackCm. */
	void StartHitReaction(const FBushidoReaction& Reaction, const FVector& Push);
	/** Pose de reacao de agora (ja ponderada pelo envelope). Lida pelo AnimInstance. */
	FBushidoReaction GetReactionPose() const;
	bool IsReacting() const;

	/** Recebe um golpe que ja acertou: aplica guarda, dano, perda de stamina e reacao. */
	FBushidoHitOutcome ReceiveHit(ABushidoFighter* Attacker, const FBushidoStrikeSpec& Spec);

	/** Derruba o lutador (knockdown). Levanta sozinho depois de FighterData->DownedDuration. */
	void EnterDowned();

	/** Levanta do chao recuperando parte da consciencia. */
	void GetUp();

	static FGameplayTag GetStrikeTag(EBushidoStrikeType Type);

	/** Disparado quando o lutador e nocauteado (Health zerada estando caido). */
	FBushidoFighterEvent OnKnockedOut;

	/** Eventos para o arbitro/juizes. */
	FBushidoFighterEvent OnStrikeThrown;
	FBushidoFighterEvent OnDowned;
	FBushidoHitEvent OnHitReceived;

	/** Chamado pela ability quando um golpe sai. */
	void NotifyStrikeThrown() { OnStrikeThrown.Broadcast(this); }

	/** Golpe em andamento (abilities ativas). */
	bool IsStrikingNow() const { return IsStriking(); }

	/** Anda em relacao ao oponente pelo mesmo caminho do controle (X frente, Y direita). */
	void ApplyMoveInput(const FVector2D& Axis);

	/** Intervalo entre rounds / fim de luta: nao golpeia nem anda. */
	void SetRoundBreak(bool bBreak);

	virtual void Tick(float DeltaSeconds) override;
	virtual ~ABushidoFighter() override;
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

	/** Musculos da queda por fisica (sobre o Manny; o MetaHuman copia pelo retarget). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bushido|Visual")
	TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimation;

	/** Dados do arquetipo. Sem ele, usa os valores padrao do UBushidoFighterData e concede todos os golpes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bushido")
	TObjectPtr<UBushidoFighterData> FighterData;

	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Movimento", meta = (ClampMin = "0"))
	float FaceOpponentInterpSpeed = 10.f;

	/** Zona morta radial do analogico esquerdo. */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input", meta = (ClampMin = "0", ClampMax = "0.9"))
	float StickDeadZone = 0.25f;

	/** Vibracao do controle ao acertar, ser acertado e cair. */
	UPROPERTY(EditDefaultsOnly, Category = "Bushido|Input")
	bool bForceFeedback = true;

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
	void PlayReaction(const TSoftObjectPtr<class UAnimMontage>& Montage, float PlayRate = 1.f, float StartTime = 0.f);

	void Input_Move(const FInputActionValue& Value);
	void Input_GuardHighStarted();
	void Input_GuardHighCompleted();
	void Input_GuardLowStarted();
	void Input_GuardLowCompleted();
	void Input_Strike(EBushidoStrikeType Type);
	void OnAbilityEnded(class UGameplayAbility* Ability);
	void FlushInputBuffer();
	bool IsStriking() const;
	void PlayRumble(float Intensity, float Duration) const;
	bool StartPhysicsFall();
	void ApplyMuscles(float Elapsed);
	void TickPhysicsFall();
	void TickGetUpBlend();
	void EndPhysics();
	void EnterGetUpStep(int32 Index);
	void TickDownedState();
	/** Visual do levantar por fase (pose da base congelada, subida esticada, solta no instavel). */
	void ApplyGetUpVisual(EBushidoGetUpPhase Phase, EBushidoGetUpPhase Previous, float PhaseDuration);
	const FBushidoGetUpVariant* GetActiveGetUpVariant() const;
	void ResetGetUp();

	void SetGuardTag(const FGameplayTag& Tag, bool bEnabled);
	void SetLooseTag(const FGameplayTag& Tag, bool bEnabled);

	TWeakObjectPtr<ABushidoFighter> Opponent;
	FTimerHandle StaminaRegenTimer;
	FTimerHandle GetUpTimer;
	double LastStaminaSpendTime = -1000.0;
	bool bAbilitySystemInitialized = false;
	FBushidoInputBuffer InputBuffer;
	double LastDemoStrikeTime = -1000.0;
	int32 DemoFallCount = 0;
	TUniquePtr<class FBushidoScenarioRunner> ScenarioRunner;
	TStrongObjectPtr<const class UBushidoFightScenario> ScenarioAsset;
	FString ScenarioName;
	double ScenarioStart = 0.0;
	void TickScenario();

	// Queda (ADR 0003)
	FBushidoFallPlan FallPlan;
	FVector FallFeet = FVector::ZeroVector;
	FVector FallDirection = FVector::BackwardVector;
	float FallCanvasZ = 0.f;
	float FallElapsed = 0.f;
	float GetUpBlendElapsed = 0.f;
	float LegDamageLeft = 0.f;
	float LegDamageRight = 0.f;
	FVector2D LastHitPush = FVector2D(-1.f, 0.f);
	FName MeshCollisionProfile;
	FTimerHandle FallTimer;
	FTimerHandle GetUpBlendTimer;
	bool bRagdoll = false;

	// Levantar por regras
	FBushidoGetUpPlan GetUpPlan;
	EBushidoGetUpPhase GetUpPhase = EBushidoGetUpPhase::None;
	int32 GetUpStep = INDEX_NONE;
	/** Instantes (tempo do mundo) do knockdown e do inicio agendado do levantar: as fases saem do tempo absoluto. */
	double DownedAt = 0.0;
	int32 GetUpVariantIndex = INDEX_NONE;
	double LastHeadHitTime = -1000.0;
	void ApplyDazeSway();
	void TickRopes();
	FBushidoReaction ActiveReaction;
	double ReactionStart = -1000.0;
	/** Passo para tras: deslocamento controlado (nao velocidade: sem chao/frenagem ele escorregaria). */
	FVector KnockbackDir = FVector::ZeroVector;
	float KnockbackMoved = 0.f;
	void TickKnockback();
	static constexpr float KnockbackTime = 0.18f;
	double GetUpStartAt = 0.0;
	static constexpr float FallStep = 1.f / 30.f;

	/** Passo fixo da recuperacao de stamina (determinismo para o rollback futuro). */
	static constexpr float StaminaRegenStep = 1.f / 20.f;
};
