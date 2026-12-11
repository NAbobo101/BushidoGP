#include "Animation/BushidoFighterAnimInstance.h"

#include "Animation/BlendSpace.h"
#include "GameFramework/Actor.h"
#include "BonePose.h"
#include "Fighters/BushidoFighter.h"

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

	Reaction = FBushidoReaction();
	if (const ABushidoFighter* Fighter = Cast<ABushidoFighter>(InAnimInstance->GetOwningActor()))
	{
		Reaction = Fighter->GetReactionPose();
	}

	if (const AActor* Owner = InAnimInstance->GetOwningActor())
	{
		const FVector Velocity = Owner->GetVelocity();
		const float Direction = UBushidoFighterAnimInstance::ComputeDirection(Velocity, Owner->GetActorRotation());
		Locomotion.SetPosition(FVector(Direction, Velocity.Size2D(), 0.f));
	}
}

bool FBushidoFighterAnimProxy::Evaluate(FPoseContext& Output)
{
	EvaluateAnimationNode(Output);
	ApplyReaction(Output.Pose, Reaction);
	return true;
}

void FBushidoFighterAnimProxy::RotateBoneCS(FCompactPose& Pose, FName Bone, const FQuat& Delta)
{
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(Bone);
	if (MeshIndex == INDEX_NONE)
	{
		return;
	}
	const FCompactPoseBoneIndex Index = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
	if (!Index.IsValid())
	{
		return;
	}
	// Gira o osso em volta da propria origem por Delta (espaco do componente):
	// R_local' = R_paiCS^-1 * Delta * R_paiCS * R_local. Os filhos acompanham.
	FCSPose<FCompactPose> CS;
	CS.InitPose(Pose);
	const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Index);
	const FQuat ParentRot = Parent.IsValid() ? CS.GetComponentSpaceTransform(Parent).GetRotation() : FQuat::Identity;
	FTransform& Local = Pose[Index];
	Local.SetRotation((ParentRot.Inverse() * Delta * ParentRot * Local.GetRotation()).GetNormalized());
}

void FBushidoFighterAnimProxy::ApplyReaction(FCompactPose& Pose, const FBushidoReaction& R)
{
	if (FMath::IsNearlyZero(R.ForwardFold) && FMath::IsNearlyZero(R.SideLean) && FMath::IsNearlyZero(R.HeadBack)
		&& FMath::IsNearlyZero(R.HeadTurn) && FMath::IsNearlyZero(R.HeadTilt) && FMath::IsNearlyZero(R.LegSwing) && FMath::IsNearlyZero(R.KneeBend))
	{
		return;
	}
	auto Rad = [](float Deg) { return FMath::DegreesToRadians(Deg); };
	const FVector Left(1.f, 0.f, 0.f), Forward(0.f, 1.f, 0.f), Up(0.f, 0.f, 1.f);
	// Em volta de +X: +angulo leva +Y (frente) para +Z (cima). Dobrar para a frente = leva o topo (+Z) para +Y = angulo negativo.
	auto Torso = [&](float Fraction)
	{
		return FQuat(Left, Rad(-R.ForwardFold * Fraction)) * FQuat(Forward, Rad(R.SideLean * Fraction));
	};
	RotateBoneCS(Pose, TEXT("spine_01"), Torso(0.4f));
	RotateBoneCS(Pose, TEXT("spine_03"), Torso(0.6f));
	// Cabeca: para tras (queixo sobe) = +X; girar o rosto para a direita = +Z; tombar para a direita = -Y.
	auto Head = [&](float Fraction)
	{
		return FQuat(Up, Rad(R.HeadTurn * Fraction)) * FQuat(Left, Rad(R.HeadBack * Fraction)) * FQuat(Forward, Rad(-R.HeadTilt * Fraction));
	};
	RotateBoneCS(Pose, TEXT("neck_01"), Head(0.4f));
	RotateBoneCS(Pose, TEXT("head"), Head(0.6f));
	if (R.LegSide != 0 && (!FMath::IsNearlyZero(R.LegSwing) || !FMath::IsNearlyZero(R.KneeBend)))
	{
		const TCHAR* Thigh = R.LegSide > 0 ? TEXT("thigh_r") : TEXT("thigh_l");
		const TCHAR* Calf = R.LegSide > 0 ? TEXT("calf_r") : TEXT("calf_l");
		// Perna para tras: leva -Z (para baixo) para -Y (tras) = angulo negativo em volta de +X; o joelho cede igual.
		RotateBoneCS(Pose, Thigh, FQuat(Left, Rad(-R.LegSwing)));
		RotateBoneCS(Pose, Calf, FQuat(Left, Rad(-R.KneeBend)));
	}
}
