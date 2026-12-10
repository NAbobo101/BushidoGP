#pragma once

#include "CoreMinimal.h"
#include "BushidoRingTypes.generated.h"

/** Cordas do ringue: limite elastico (regra deterministica em passo fixo) e visual que cede. */
USTRUCT(BlueprintType)
struct FBushidoRopeSettings
{
	GENERATED_BODY()

	/** Quanto a corda cede alem da linha (cm) antes de travar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0"))
	float MaxGive = 25.f;

	/** Mola: empurrao para dentro como "comando de movimento" (1 = anula andar contra a corda quando ela cede MaxGive). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0"))
	float Stiffness = 1.f;

	/** Empurrao minimo ao encostar (para devolver mesmo quando cedeu pouco). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "0", ClampMax = "1"))
	float MinPush = 0.25f;

	/** Raio do corpo contra a corda (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cordas", meta = (ClampMin = "1"))
	float BodyRadius = 38.f;
};

/** Contato com as cordas num instante. */
struct FBushidoRopeContact
{
	/** Quanto o corpo passou da linha das cordas (cm); <= 0 sem contato. */
	float Penetration = 0.f;
	/** Normal para dentro do ringue (no plano). */
	FVector2D Inward = FVector2D::ZeroVector;
	/** Lado: 0 +X, 1 -X, 2 +Y, 3 -Y. */
	int32 Side = INDEX_NONE;
};

/** Regras puras das cordas (sem mundo, testaveis). Ringue quadrado centrado em Center com meia-largura HalfSize entre as cordas. */
struct BUSHIDOGP_API FBushidoRopeRules
{
	static FBushidoRopeContact Contact(const FVector2D& Position, const FVector2D& Center, float HalfSize, float BodyRadius);

	/** Posicao corrigida: nunca passa de MaxGive alem da linha. */
	static FVector2D Clamp(const FVector2D& Position, const FVector2D& Center, float HalfSize, const FBushidoRopeSettings& S);

	/** Empurrao para dentro (comando de movimento 0..Stiffness) que a corda aplica. */
	static FVector2D PushBack(const FBushidoRopeContact& Contact, const FBushidoRopeSettings& S);

	/** Quanto a corda se curva (cm) para o visual. */
	static float Deflection(const FBushidoRopeContact& Contact, const FBushidoRopeSettings& S);
};
