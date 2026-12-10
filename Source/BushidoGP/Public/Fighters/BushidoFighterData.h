#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BushidoFighterData.generated.h"

class UBushidoGameplayAbility;
class UGameplayEffect;
class USkeletalMesh;
class UAnimInstance;
class UAnimMontage;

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

	/** Montagem do golpe basico (jab) usada pelo UBushidoGA_Strike quando a ability nao define uma. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UAnimMontage> JabMontage;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movimento", meta = (ClampMin = "0"))
	float WalkSpeed = 260.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movimento", meta = (ClampMin = "0", ClampMax = "1"))
	float GuardWalkSpeedMultiplier = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UBushidoGameplayAbility>> DefaultAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> InitialEffects;
};
