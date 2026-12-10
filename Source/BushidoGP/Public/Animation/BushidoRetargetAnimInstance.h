#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "BushidoRetargetAnimInstance.generated.h"

class UIKRetargeter;

/** Grafo nativo: copia a pose da malha pai (Manny invisivel) por IK Retargeter. */
struct FBushidoRetargetAnimProxy : public FAnimInstanceProxy
{
	FBushidoRetargetAnimProxy() = default;
	explicit FBushidoRetargetAnimProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual FAnimNode_Base* GetCustomRootNode() override { return &Retarget; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(&Retarget); }

private:
	FAnimNode_RetargetPoseFromMesh Retarget;
};

/**
 * AnimInstance C++ do corpo MetaHuman (sem AnimBP): a malha deve estar anexada a malha do Manny,
 * que roda a animacao; o retarget ajusta as proporcoes (serve do peso-leve ao superpesado).
 */
UCLASS(Transient, NotBlueprintable)
class BUSHIDOGP_API UBushidoRetargetAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Bushido")
	TObjectPtr<UIKRetargeter> Retargeter;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBushidoRetargetAnimProxy(this); }
};
