#include "Animation/BushidoFighterAnimInstance.h"

#include "Animation/BlendSpace.h"
#include "GameFramework/Actor.h"

float UBushidoFighterAnimInstance::ComputeDirection(const FVector& Velocity, const FRotator& ActorRotation)
{
	if (Velocity.SizeSquared2D() < KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	return FRotator::NormalizeAxis(Velocity.Rotation().Yaw - ActorRotation.Yaw);
}

void FBushidoFighterAnimProxy::Initialize(UAnimInstance* InAnimInstance)
{
	Slot.SlotName = FAnimSlotGroup::DefaultSlotName;
	Slot.Source.SetLinkNode(&Locomotion);
	Locomotion.SetLoop(true);
	FAnimInstanceProxy::Initialize(InAnimInstance);
}

void FBushidoFighterAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	const UBushidoFighterAnimInstance* Instance = CastChecked<UBushidoFighterAnimInstance>(InAnimInstance);
	if (Instance->LocomotionBlendSpace != CurrentBlendSpace)
	{
		CurrentBlendSpace = Instance->LocomotionBlendSpace;
		Locomotion.SetBlendSpace(CurrentBlendSpace);
	}

	if (const AActor* Owner = InAnimInstance->GetOwningActor())
	{
		const FVector Velocity = Owner->GetVelocity();
		const float Direction = UBushidoFighterAnimInstance::ComputeDirection(Velocity, Owner->GetActorRotation());
		Locomotion.SetPosition(FVector(Direction, Velocity.Size2D(), 0.f));
	}
}
