#include "Animation/BushidoRetargetAnimInstance.h"

#include "Retargeter/IKRetargeter.h"

void FBushidoRetargetAnimProxy::Initialize(UAnimInstance* InAnimInstance)
{
	Retarget.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
	Retarget.bSuppressWarnings = true;
	FAnimInstanceProxy::Initialize(InAnimInstance);
}

void FBushidoRetargetAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	// O no reinicializa o processador sozinho quando o asset muda.
	const UBushidoRetargetAnimInstance* Instance = CastChecked<UBushidoRetargetAnimInstance>(InAnimInstance);
	Retarget.IKRetargeterAsset = Instance->Retargeter;
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
}
