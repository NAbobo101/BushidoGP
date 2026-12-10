#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_BlendSpacePlayer.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "BushidoFighterAnimInstance.generated.h"

class UBlendSpace;

/** Grafo nativo do lutador: Slot "DefaultSlot" (montagens dos golpes) sobre o blendspace de locomocao em guarda. */
struct FBushidoFighterAnimProxy : public FAnimInstanceProxy
{
	FBushidoFighterAnimProxy() = default;
	explicit FBushidoFighterAnimProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual FAnimNode_Base* GetCustomRootNode() override { return &Slot; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(&Slot); OutNodes.Add(&Locomotion); }

private:
	FAnimNode_Slot Slot;
	FAnimNode_BlendSpacePlayer_Standalone Locomotion;
	UBlendSpace* CurrentBlendSpace = nullptr;
};

/**
 * AnimInstance C++ do lutador (sem AnimBP): locomocao 8 direcoes relativa a frente do lutador
 * (eixo X = direcao -180..180, eixo Y = velocidade) + slot para montagens.
 */
UCLASS(Transient, NotBlueprintable)
class BUSHIDOGP_API UBushidoFighterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bushido")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	/** Direcao (graus) da velocidade em relacao a frente do ator: 0 frente, -90 esquerda, 90 direita, 180 tras. */
	static float ComputeDirection(const FVector& Velocity, const FRotator& ActorRotation);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBushidoFighterAnimProxy(this); }
};
