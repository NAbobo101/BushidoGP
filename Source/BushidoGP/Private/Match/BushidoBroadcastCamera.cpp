#include "Match/BushidoBroadcastCamera.h"

#include "Camera/CameraComponent.h"
#include "Fighters/BushidoFighter.h"

float FBushidoCameraRules::OrbitYaw(const FVector2D& A, const FVector2D& B, const FBushidoCameraSettings& S)
{
	const FVector2D Axis = B - A;
	if (Axis.IsNearlyZero())
	{
		return S.HomeYaw;
	}
	// As duas perpendiculares a linha da luta; fica com a mais perto do lado da camera principal.
	const float AxisYaw = FMath::RadiansToDegrees(FMath::Atan2(Axis.Y, Axis.X));
	float Best = S.HomeYaw;
	float BestDelta = TNumericLimits<float>::Max();
	for (const float Candidate : { AxisYaw + 90.f, AxisYaw - 90.f })
	{
		const float Delta = FMath::Abs(FMath::FindDeltaAngleDegrees(S.HomeYaw, Candidate));
		if (Delta < BestDelta)
		{
			BestDelta = Delta;
			Best = Candidate;
		}
	}
	const float Offset = FMath::Clamp(FMath::FindDeltaAngleDegrees(S.HomeYaw, Best), -S.MaxOrbit, S.MaxOrbit);
	return S.HomeYaw + Offset;
}

void FBushidoCameraRules::TargetPose(const FVector& A, const FVector& B, const FBushidoCameraSettings& S, FVector& OutLocation, FRotator& OutRotation)
{
	const FVector Mid = (A + B) * 0.5f;
	const float Separation = FVector::Dist2D(A, B);
	const float Yaw = OrbitYaw(FVector2D(A), FVector2D(B), S);
	const float Distance = S.MinDistance + Separation * S.DistancePerSeparation;
	const FVector Dir(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)), 0.f);
	OutLocation = Mid + Dir * Distance + FVector(0.f, 0.f, S.Height);
	OutRotation = (Mid + FVector(0.f, 0.f, S.LookHeight) - OutLocation).Rotation();
}

ABushidoBroadcastCamera::ABushidoBroadcastCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->SetFieldOfView(60.f);
}

void ABushidoBroadcastCamera::SetFighters(ABushidoFighter* InA, ABushidoFighter* InB)
{
	A = InA;
	B = InB;
	Snap();
}

void ABushidoBroadcastCamera::Snap()
{
	if (A.IsValid() && B.IsValid())
	{
		FVector L;
		FRotator R;
		FBushidoCameraRules::TargetPose(A->GetBodyLocation(), B->GetBodyLocation(), Settings, L, R);
		SetActorLocationAndRotation(L, R);
	}
}

void ABushidoBroadcastCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!A.IsValid() || !B.IsValid())
	{
		return;
	}
	FVector L;
	FRotator R;
	FBushidoCameraRules::TargetPose(A->GetBodyLocation(), B->GetBodyLocation(), Settings, L, R);
	// RInterpTo pega o caminho mais curto (Lerp de rotator daria a volta ao cruzar +-180).
	SetActorLocationAndRotation(FMath::VInterpTo(GetActorLocation(), L, DeltaSeconds, Settings.Smoothing),
		FMath::RInterpTo(GetActorRotation(), R, DeltaSeconds, Settings.Smoothing));
}
