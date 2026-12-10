#include "Match/BushidoRingRopes.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Fighters/BushidoFighter.h"
#include "Match/BushidoGameMode.h"
#include "Match/BushidoRingTypes.h"
#include "UObject/ConstructorHelpers.h"

ABushidoRingRopes::ABushidoRingRopes()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	RopeMesh = Cylinder.Object;
}

void ABushidoRingRopes::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildSegments();
	UpdateRopes();
}

void ABushidoRingRopes::BeginPlay()
{
	Super::BeginPlay();
	// No PIE o mundo e copiado sem os segmentos transitorios do editor: monta de novo.
	if (Segments.Num() != 4 * RopeHeights.Num() * 2 || !Segments[0])
	{
		BuildSegments();
	}
	UpdateRopes();
}

void ABushidoRingRopes::BuildSegments()
{
	for (UStaticMeshComponent* S : Segments)
	{
		if (S)
		{
			S->DestroyComponent();
		}
	}
	Segments.Reset();
	const int32 Count = 4 * RopeHeights.Num() * 2;
	for (int32 i = 0; i < Count; ++i)
	{
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Corda_%02d"), i), RF_Transient);
		S->SetupAttachment(RootComponent);
		S->SetStaticMesh(RopeMesh);
		if (RopeMaterial)
		{
			S->SetMaterial(0, RopeMaterial);
		}
		S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		S->SetCastShadow(true);
		S->RegisterComponent();
		Segments.Add(S);
	}
	Deflections.Init(0.f, 4 * RopeHeights.Num());
}

void ABushidoRingRopes::PlaceSegment(UStaticMeshComponent* Segment, const FVector& A, const FVector& B) const
{
	// Cilindro basico: 100 cm de altura no eixo Z, 100 cm de diametro.
	const FVector Dir = B - A;
	const float Length = Dir.Size();
	const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector, Dir.GetSafeNormal());
	Segment->SetRelativeTransform(FTransform(Rot, (A + B) * 0.5f, FVector(RopeRadius * 2.f / 100.f, RopeRadius * 2.f / 100.f, Length / 100.f)));
}

float ABushidoRingRopes::GetDeflection(int32 Side, int32 Rope) const
{
	const int32 Index = Side * RopeHeights.Num() + Rope;
	return Deflections.IsValidIndex(Index) ? Deflections[Index] : 0.f;
}

void ABushidoRingRopes::UpdateRopes()
{
	if (Segments.Num() != 4 * RopeHeights.Num() * 2)
	{
		return;
	}
	const FBushidoRopeSettings& Settings = GetDefault<ABushidoGameMode>()->GetRopeSettings();
	const FVector Center = GetActorLocation();

	// Por lado: o lutador que mais empurra, onde (coordenada ao longo da corda) e se esta no chao.
	float Push[4] = { 0.f, 0.f, 0.f, 0.f };
	float Along[4] = { 0.f, 0.f, 0.f, 0.f };
	bool bLow[4] = { false, false, false, false };
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ABushidoFighter> It(World); It; ++It)
		{
			const FVector Body = It->IsDowned() ? It->GetBodyLocation() : It->GetActorLocation();
			const FBushidoRopeContact C = FBushidoRopeRules::Contact(FVector2D(Body), FVector2D(Center), HalfSize, Settings.BodyRadius);
			if (C.Side == INDEX_NONE)
			{
				continue;
			}
			const float D = FBushidoRopeRules::Deflection(C, Settings);
			if (D > Push[C.Side])
			{
				Push[C.Side] = D;
				Along[C.Side] = C.Side < 2 ? Body.Y - Center.Y : Body.X - Center.X;
				bLow[C.Side] = It->IsDowned();
			}
		}
	}

	for (int32 Side = 0; Side < 4; ++Side)
	{
		// Cantos do lado e normal para fora.
		const float H = HalfSize;
		const FVector Out = Side == 0 ? FVector(1, 0, 0) : Side == 1 ? FVector(-1, 0, 0) : Side == 2 ? FVector(0, 1, 0) : FVector(0, -1, 0);
		const FVector AlongDir = Side < 2 ? FVector(0, 1, 0) : FVector(1, 0, 0);
		for (int32 R = 0; R < RopeHeights.Num(); ++R)
		{
			const float Z = RopeHeights[R];
			const float Bend = (bLow[Side] && Z > GroundBodyHeight) ? 0.f : Push[Side];
			Deflections[Side * RopeHeights.Num() + R] = Bend;
			const FVector A = Out * H - AlongDir * H + FVector(0, 0, Z);
			const FVector B = Out * H + AlongDir * H + FVector(0, 0, Z);
			const float T = FMath::Clamp(Along[Side], -H + 30.f, H - 30.f);
			const FVector P = Out * (H + Bend) + AlongDir * T + FVector(0, 0, Z);
			const int32 Seg = (Side * RopeHeights.Num() + R) * 2;
			PlaceSegment(Segments[Seg], A, P);
			PlaceSegment(Segments[Seg + 1], P, B);
		}
	}
}

void ABushidoRingRopes::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRopes();
}
