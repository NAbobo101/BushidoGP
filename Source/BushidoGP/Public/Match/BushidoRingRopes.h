#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BushidoRingRopes.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

/**
 * Cordas visuais do ringue (sem colisao: o limite e a regra das cordas no lutador).
 * Cada corda e dois segmentos que se curvam no ponto onde um lutador encosta.
 * O ator fica no centro do ringue, na altura da lona.
 */
UCLASS()
class BUSHIDOGP_API ABushidoRingRopes : public AActor
{
	GENERATED_BODY()

public:
	ABushidoRingRopes();

	/** Alturas das cordas acima da lona (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas")
	TArray<float> RopeHeights = { 20.f, 48.75f, 77.5f, 106.25f, 135.f };

	/** Meia-largura entre as cordas (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "100"))
	float HalfSize = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0.5"))
	float RopeRadius = 1.75f;

	/** Cordas acima desta altura nao cedem para quem esta no chao. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas")
	float GroundBodyHeight = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas")
	TObjectPtr<UStaticMesh> RopeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas")
	TObjectPtr<UMaterialInterface> RopeMaterial;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Quanto a corda Rope do lado Side (0 +X, 1 -X, 2 +Y, 3 -Y) esta curvada agora (cm). */
	float GetDeflection(int32 Side, int32 Rope) const;

	/** Atualiza a forma das cordas pelos lutadores do mundo (chamado no Tick; publico para testes). */
	void UpdateRopes();

private:
	void BuildSegments();
	void PlaceSegment(UStaticMeshComponent* Segment, const FVector& A, const FVector& B) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Segments;

	TArray<float> Deflections;
};
