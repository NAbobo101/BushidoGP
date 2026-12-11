#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BushidoBroadcastCamera.generated.h"

class UCameraComponent;
class ABushidoFighter;

USTRUCT(BlueprintType)
struct FBushidoCameraSettings
{
	GENERATED_BODY()

	/** Lado do ringue da camera principal (yaw, graus, a partir do centro: -90 = lado -Y). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float HomeYaw = -90.f;

	/** Quanto pode girar para ficar perpendicular a linha da luta (graus para cada lado). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", ClampMax = "89"))
	float MaxOrbit = 60.f;

	/** Distancia minima ao ponto medio e quanto abre por cm de separacao. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float MinDistance = 480.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float DistancePerSeparation = 1.4f;

	/** Altura da camera acima do ponto medio (cm) e do ponto mirado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float Height = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float LookHeight = 40.f;

	/** Suavizacao (1/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float Smoothing = 4.f;
};

/** Regras puras da camera de transmissao. */
struct BUSHIDOGP_API FBushidoCameraRules
{
	/** Yaw (graus) da camera em volta do ponto medio: perpendicular a linha da luta, preso ao lado da camera principal. */
	static float OrbitYaw(const FVector2D& A, const FVector2D& B, const FBushidoCameraSettings& S);

	/** Pose alvo da camera (sem suavizacao). */
	static void TargetPose(const FVector& A, const FVector& B, const FBushidoCameraSettings& S, FVector& OutLocation, FRotator& OutRotation);
};

/** Camera de transmissao: fica de um lado do ringue, enquadra os dois lutadores e acompanha a linha da luta. */
UCLASS()
class BUSHIDOGP_API ABushidoBroadcastCamera : public AActor
{
	GENERATED_BODY()

public:
	ABushidoBroadcastCamera();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FBushidoCameraSettings Settings;

	void SetFighters(ABushidoFighter* InA, ABushidoFighter* InB);
	virtual void Tick(float DeltaSeconds) override;

	/** Vai direto para a pose alvo (sem suavizar). */
	void Snap();

private:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	TWeakObjectPtr<ABushidoFighter> A;
	TWeakObjectPtr<ABushidoFighter> B;
};
