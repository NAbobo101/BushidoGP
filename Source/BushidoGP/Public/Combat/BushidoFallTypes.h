#pragma once

#include "CoreMinimal.h"
#include "BushidoFallTypes.generated.h"

class UAnimMontage;

/** Como o corpo cede (define a ordem em que os musculos perdem forca). ADR 0003. */
UENUM(BlueprintType)
enum class EBushidoFallKind : uint8
{
	Collapse,	// cabeca: as pernas somem e o corpo desaba
	Forward,	// barriga: dobra e cai para a frente
	Left,		// perna esquerda cede
	Right		// perna direita cede
};

/** Grupos de musculos da queda por fisica. */
enum class EBushidoLimbGroup : uint8
{
	Spine,
	LegLeft,
	LegRight,
	Arms,
	Head,
	Count
};

UENUM(BlueprintType)
enum class EBushidoBodyOrientation : uint8
{
	FaceUp,
	FaceDown
};

/** Dano acumulado que decide a queda. Direcao do ultimo golpe no espaco do lutador (X frente, Y direita). */
struct FBushidoDamageProfile
{
	float Head = 0.f;
	float Body = 0.f;
	float LegLeft = 0.f;
	float LegRight = 0.f;
	FVector2D LastHitPush = FVector2D(-1.f, 0.f);
};

struct FBushidoFallPlan
{
	EBushidoFallKind Kind = EBushidoFallKind::Collapse;
	/** Direcao da queda no espaco do lutador (X frente, Y direita), unitaria. */
	FVector2D LocalDirection = FVector2D(-1.f, 0.f);
};

/** Parametros da queda (no UBushidoFighterData). */
USTRUCT(BlueprintType)
struct FBushidoFallSettings
{
	GENERATED_BODY()

	/** Queda por fisica (PhysicalAnimation + ragdoll). Desligado ou sem physics asset: usa KnockdownMontage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Queda")
	bool bPhysicsFall = true;

	/** Corpo de referencia deitado (regra deterministica): comprimento dos pes a cabeca (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpo caido", meta = (ClampMin = "50"))
	float BodyLength = 170.f;

	/** Raio do corpo de referencia (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpo caido", meta = (ClampMin = "5"))
	float BodyRadius = 22.f;

	/** Altura do eixo do corpo deitado acima da lona (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpo caido", meta = (ClampMin = "0"))
	float BodyHeight = 15.f;

	/** Fracao do comprimento onde fica o quadril (a partir dos pes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpo caido", meta = (ClampMin = "0", ClampMax = "1"))
	float PelvisFraction = 0.45f;

	/** Velocidade dada ao corpo na direcao da queda (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fisica", meta = (ClampMin = "0"))
	float FallSpeed = 180.f;

	/** Forca dos musculos (orientacao) no inicio da queda. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fisica", meta = (ClampMin = "0"))
	float MuscleStrength = 1500.f;

	/** Segundos ate todos os musculos cederem. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fisica", meta = (ClampMin = "0.05"))
	float MuscleFadeTime = 0.7f;

	/** Segundos da transicao fisica -> animacao ao levantar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fisica", meta = (ClampMin = "0"))
	float GetUpBlendTime = 0.4f;
};

/** Reacao ao golpe por fisica: a parte atingida vira fisica com musculos fortes e leva um empurrao. */
USTRUCT(BlueprintType)
struct FBushidoFlinchSettings
{
	GENERATED_BODY()

	/** Desligado ou sem physics asset: usa HitReactMontage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao")
	bool bPhysicsFlinch = true;

	/** Velocidade (cm/s) dada a parte atingida por ponto de dano. Alta porque a cadeia presa ao tronco absorve ~3/4 (medido). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float SpeedPerDamage = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float MaxSpeed = 2000.f;

	/** Duracao base (s) e extra por ponto de dano. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0.05"))
	float Duration = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float DurationPerDamage = 0.015f;

	/** Musculos que trazem a parte de volta para a pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0"))
	float MuscleStrength = 400.f;

	/** Bloqueado: fracao do empurrao, nos bracos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reacao", meta = (ClampMin = "0", ClampMax = "1"))
	float BlockedFraction = 0.35f;
};

/** Qual parte do corpo reage. */
enum class EBushidoFlinchPart : uint8
{
	Head,
	Torso,
	LegLeft,
	LegRight,
	Arms
};

/** Uma forma de levantar. */
USTRUCT(BlueprintType)
struct FBushidoGetUpVariant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Levantar")
	TSoftObjectPtr<UAnimMontage> Montage;

	/** Posicao do corpo de onde esta animacao parte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Levantar")
	EBushidoBodyOrientation Orientation = EBushidoBodyOrientation::FaceUp;

	/** Serve para qualquer posicao (reserva). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Levantar")
	bool bAnyOrientation = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Levantar", meta = (ClampMin = "0"))
	float StartTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Levantar", meta = (ClampMin = "0.1"))
	float PlayRate = 1.f;

	/** Quadro (s) da pose da base (sentado/agachado/quatro apoios): congelado nas fases Turning e Base. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fases", meta = (ClampMin = "0"))
	float BaseTime = 0.f;

	/** Montagem da subida (opcional): quando a base vem de outra animacao (ex.: ajoelhado) e a subida de outra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fases")
	TSoftObjectPtr<UAnimMontage> RiseMontage;

	/** Trecho (s) da subida, esticado para durar a fase Rising da regra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fases", meta = (ClampMin = "0"))
	float RiseStart = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fases", meta = (ClampMin = "0"))
	float RiseEnd = 0.f;
};

/** Regras puras da queda e do levantar (sem mundo, testaveis). */
struct BUSHIDOGP_API FBushidoFallRules
{
	/** Direcao e tipo da queda a partir do dano acumulado. */
	static FBushidoFallPlan Plan(const FBushidoDamageProfile& Damage);

	/** Atraso (0..1 do MuscleFadeTime) ate o grupo comecar a ceder, por tipo de queda. */
	static float LimbFadeDelay(EBushidoFallKind Kind, EBushidoLimbGroup Group);

	/** Forca (0..1) do grupo no instante Elapsed da queda. */
	static float LimbStrength(EBushidoFallKind Kind, EBushidoLimbGroup Group, float Elapsed, float FadeTime);

	/** Corpo de referencia deitado: pes em FeetWorld, cabeca na direcao da queda. */
	static void BodySegment(const FVector& FeetWorld, float CanvasZ, const FVector& WorldDirection, const FBushidoFallSettings& Settings,
		FVector& OutFeet, FVector& OutHead);

	/** Folga (cm) entre uma esfera e um segmento com raio; <= 0 = encostou. */
	static float SphereSegmentGap(const FVector& Point, float Radius, const FVector& A, const FVector& B, float SegmentRadius);

	/** Barriga para cima ou para baixo a partir de quatro ossos do corpo deitado. */
	static EBushidoBodyOrientation Orientation(const FVector& Pelvis, const FVector& Head, const FVector& ThighLeft, const FVector& ThighRight);

	/** Indice da variacao de levantar (orientacao exata, senao a reserva), ou INDEX_NONE. */
	static int32 ChooseGetUp(const TArray<FBushidoGetUpVariant>& Variants, EBushidoBodyOrientation Orientation);

	/** Parte que reage a um golpe: bloqueado -> bracos; senao pela regiao (perna pelo lado do impacto). */
	static EBushidoFlinchPart FlinchPart(bool bBlocked, bool bHead, bool bLeg, float ImpactSideRight);

	/** Osso a partir do qual a parte vira fisica. */
	static const TCHAR* FlinchBone(EBushidoFlinchPart Part);

	/** Velocidade (cm/s) e duracao (s) da reacao. */
	static float FlinchSpeed(float Damage, bool bBlocked, const FBushidoFlinchSettings& S);
	static float FlinchDuration(float Damage, const FBushidoFlinchSettings& S);

	/** Peso da fisica na reacao (sobe rapido, volta suave). Elapsed/Duration em segundos. */
	static float FlinchWeight(float Elapsed, float Duration);

	/** Velocidade do levantar: grogue (dano na cabeca alto) levanta mais devagar. HeadDamageFraction 0..1. */
	static float GetUpPlayRate(float BaseRate, float HeadDamageFraction);
};
