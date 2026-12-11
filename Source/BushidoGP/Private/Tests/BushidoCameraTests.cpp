#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Match/BushidoBroadcastCamera.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoCameraRulesTest, "Bushido.Camera.Rules", BushidoTest::Flags)
bool FBushidoCameraRulesTest::RunTest(const FString&)
{
	const FBushidoCameraSettings S; // camera principal no lado -Y (yaw -90)
	TestEqual(TEXT("Luta no eixo X: camera perpendicular, do lado -Y"), FBushidoCameraRules::OrbitYaw(FVector2D(-50, 0), FVector2D(50, 0), S), -90.f, 0.01f);
	TestEqual(TEXT("Inverter A e B nao muda o lado"), FBushidoCameraRules::OrbitYaw(FVector2D(50, 0), FVector2D(-50, 0), S), -90.f, 0.01f);
	TestEqual(TEXT("Linha a 30 graus: acompanha (perpendicular)"), FBushidoCameraRules::OrbitYaw(FVector2D(0, 0), FVector2D(86.6, 50), S), -60.f, 0.1f);
	const float Along = FBushidoCameraRules::OrbitYaw(FVector2D(0, -50), FVector2D(0, 50), S);
	TestTrue(TEXT("Luta apontando para a camera: gira no maximo 60 graus, nunca cruza para o outro lado"), FMath::Abs(FMath::FindDeltaAngleDegrees(-90.f, Along)) <= 60.01f);

	FVector Near, Far;
	FRotator R;
	FBushidoCameraRules::TargetPose(FVector(-40, 0, 200), FVector(40, 0, 200), S, Near, R);
	FBushidoCameraRules::TargetPose(FVector(-200, 0, 200), FVector(200, 0, 200), S, Far, R);
	TestTrue(TEXT("Abre quando eles se afastam"), FVector::Dist2D(Far, FVector::ZeroVector) > FVector::Dist2D(Near, FVector::ZeroVector) + 300.f);
	TestTrue(TEXT("Mira o meio, de cima para baixo"), R.Pitch < 0.f && FMath::Abs(FMath::FindDeltaAngleDegrees(R.Yaw, 90.f)) < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoCameraWorldTest, "Bushido.Camera.World.FramesFighters", BushidoTest::Flags)
bool FBushidoCameraWorldTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena(120.f);
	ABushidoBroadcastCamera* Cam = Arena.World->SpawnActor<ABushidoBroadcastCamera>();
	Cam->SetFighters(Arena.A, Arena.B);
	Arena.B->SetActorLocation(FVector(60.f, 150.f, 200.f));
	Arena.Tick(3.f);
	const FVector Mid = (Arena.A->GetActorLocation() + Arena.B->GetActorLocation()) * 0.5f;
	const FVector Look = Cam->GetActorForwardVector();
	const FVector ToMid = (Mid - Cam->GetActorLocation()).GetSafeNormal();
	const float Angle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Look, ToMid)));
	AddInfo(FString::Printf(TEXT("camera em %s, olhando %.1f graus do meio dos lutadores"), *Cam->GetActorLocation().ToCompactString(), Angle));
	TestTrue(TEXT("Depois de suavizar, mira o meio dos dois"), Angle < 5.f);
	TestTrue(TEXT("Continua do lado da camera principal (-Y)"), Cam->GetActorLocation().Y < Mid.Y);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
