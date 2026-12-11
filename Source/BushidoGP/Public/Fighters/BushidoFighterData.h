#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Combat/BushidoCombatTypes.h"
#include "Combat/BushidoFallTypes.h"
#include "Combat/BushidoGetUpTypes.h"
#include "Combat/BushidoDazeTypes.h"
#include "Combat/BushidoReactionTypes.h"
#include "BushidoFighterData.generated.h"

class UBushidoGameplayAbility;
class UGameplayEffect;
class USkeletalMesh;
class UAnimInstance;
class UAnimMontage;
class UBlendSpace;
class UIKRetargeter;

/** Dados de balanceamento de um lutador (arquetipo). Nada de numero de luta hardcoded no C++. */
UCLASS(BlueprintType)
class BUSHIDOGP_API UBushidoFighterData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identidade")
	FText DisplayName;

	/** Visual: malha e AnimBP aplicados ao lutador ao entrar no mundo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TSoftClassPtr<UAnimInstance> AnimClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	FVector MeshOffset = FVector(0.f, 0.f, -92.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	FRotator MeshRotation = FRotator(0.f, -90.f, 0.f);

	/** Blendspace de locomocao em guarda (eixos: Direcao -180..180, Velocidade 0..600). Usado quando AnimClass esta vazio. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UBlendSpace> LocomotionBlendSpace;

	/** MetaHuman: se Body estiver definido, a malha do Manny vira esqueleto invisivel e o MetaHuman copia a pose por retarget. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual|MetaHuman")
	TSoftObjectPtr<USkeletalMesh> MetaHumanBody;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual|MetaHuman")
	TSoftObjectPtr<USkeletalMesh> MetaHumanFace;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual|MetaHuman")
	TSoftObjectPtr<UIKRetargeter> MetaHumanRetargeter;

	/** Montagens dos golpes (no esqueleto do Manny). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> JabMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> CrossMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> BodyKickMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> LegKickMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> KneeMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> SoccerKickMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> StompMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> UpkickMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> HookMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> UppercutMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> ElbowMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> HighKickMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TSoftObjectPtr<UAnimMontage> GroundPunchMontage;

	/** Substitui o frame data padrao (C++) de um golpe. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golpes")
	TMap<EBushidoStrikeType, FBushidoStrikeSpec> StrikeOverrides;

	/** Reacoes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reacoes")
	TSoftObjectPtr<UAnimMontage> HitReactMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reacoes")
	TSoftObjectPtr<UAnimMontage> KnockdownMontage;

	/** Segundos pulados no inicio da montagem de knockdown (clipes que so desabam no fim). Ela deve terminar deitada. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reacoes", meta = (ClampMin = "0"))
	float KnockdownStartTime = 0.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reacoes")
	TSoftObjectPtr<UAnimMontage> GetUpMontage;

	/** Segundos no chao depois de um knockdown antes de levantar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Regras", meta = (ClampMin = "0"))
	float DownedDuration = 4.f;

	/** Fracao da consciencia que sobra ao cair: e o que os golpes no chao (tiro de meta, pisao) precisam tirar para o nocaute. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Regras", meta = (ClampMin = "0", ClampMax = "1"))
	float DownedHealthFraction = 0.2f;

	/** Queda por fisica guiada pelo dano e corpo de referencia deitado (ADR 0003). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Queda")
	FBushidoFallSettings Fall;

	/** Queixo: atordoamento por golpe na cabeca, recuperacao e efeitos (pernas falhando). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Queda")
	FBushidoDazeSettings Chin;

	/** Reacao ao golpe por regras (pose por cima da animacao; ADR 0008). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reacoes")
	FBushidoReactionSettings Reaction;

	/** Regras do levantar: fases, tempos e modificadores (cabeca, perna, gas, cordas). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Queda")
	FBushidoGetUpSettings GetUpRules;

	/** Formas de levantar, escolhidas pela posicao do corpo (barriga para cima/baixo). Vazio: GetUpMontage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Queda")
	TArray<FBushidoGetUpVariant> GetUpVariants;

	/** Fracao da consciencia (Health) recuperada ao levantar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Regras", meta = (ClampMin = "0", ClampMax = "1"))
	float GetUpHealthFraction = 0.35f;

	const TSoftObjectPtr<UAnimMontage>& GetStrikeMontage(EBushidoStrikeType Type) const
	{
		switch (Type)
		{
		case EBushidoStrikeType::Cross: return CrossMontage;
		case EBushidoStrikeType::BodyKick: return BodyKickMontage;
		case EBushidoStrikeType::LegKick: return LegKickMontage;
		case EBushidoStrikeType::Knee: return KneeMontage;
		case EBushidoStrikeType::SoccerKick: return SoccerKickMontage;
		case EBushidoStrikeType::Stomp: return StompMontage;
		case EBushidoStrikeType::Upkick: return UpkickMontage;
		case EBushidoStrikeType::Hook: return HookMontage;
		case EBushidoStrikeType::Uppercut: return UppercutMontage;
		case EBushidoStrikeType::Elbow: return ElbowMontage;
		case EBushidoStrikeType::HighKick: return HighKickMontage;
		case EBushidoStrikeType::GroundPunch: return GroundPunchMontage;
		default: return JabMontage;
		}
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vitais", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vitais", meta = (ClampMin = "1"))
	float MaxStamina = 100.f;

	/** Stamina recuperada por segundo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vitais", meta = (ClampMin = "0"))
	float StaminaRegenRate = 12.f;

	/** Segundos sem gastar stamina antes de comecar a recuperar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vitais", meta = (ClampMin = "0"))
	float StaminaRegenDelay = 0.8f;

	/** Multiplicador da recuperacao enquanto segura a guarda. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vitais", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardRegenMultiplier = 0.4f;

	/** Segundos que um golpe apertado durante outro fica guardado para sair em seguida (buffer de comando). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Controle", meta = (ClampMin = "0", ClampMax = "1"))
	float InputBufferWindow = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movimento", meta = (ClampMin = "0"))
	float WalkSpeed = 260.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movimento", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardWalkSpeedMultiplier = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UBushidoGameplayAbility>> DefaultAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> InitialEffects;
};
