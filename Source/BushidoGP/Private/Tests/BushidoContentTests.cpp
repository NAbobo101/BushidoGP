#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimMontage.h"
#include "Animation/BlendSpace.h"
#include "BushidoTestArena.h"
#include "Combat/BushidoGA_Strike.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Retargeter/IKRetargeter.h"

// Testes com o conteudo real do jogo (DataAssets ligados pelo Tools/Python/wire_fighters.py).
// Pegam asset faltando, montagem no esqueleto errado e frame data fora do clipe sem ninguem abrir o PIE.

namespace BushidoContentTest
{
	const TCHAR* const FighterPaths[] = {
		TEXT("/Game/Bushido/Data/DA_Fighter_Greybox.DA_Fighter_Greybox"),
		TEXT("/Game/Bushido/Data/DA_Fighter_Opponent.DA_Fighter_Opponent"),
	};

	UBushidoFighterData* Load(const TCHAR* Path)
	{
		return LoadObject<UBushidoFighterData>(nullptr, Path);
	}

	/** Golpes em pe que precisam ter montagem e frame data proprios. */
	/** Distancia entre os centros dos lutadores na troca em pe (cm). */
	constexpr float FightDistance = 90.f;

	/** Ate onde o jogador anda na direcao do oponente caido antes de chutar (cm, centro a centro). */
	constexpr float GroundDistance = 55.f;
	/** Distancia do clinch/curta (gancho, uppercut, cotovelada). */
	constexpr float CloseDistance = 65.f;

	/** Anda com A ate o oponente (como o jogador no analogico), no maximo 3 s. */
	void Approach(const BushidoTest::FArena& Arena, float Distance)
	{
		for (float T = 0.f; T < 3.f && FVector::Dist2D(Arena.A->GetActorLocation(), Arena.B->GetBodyLocation()) > Distance; T += 1.f / 60.f)
		{
			Arena.A->AddMovementInput((Arena.B->GetBodyLocation() - Arena.A->GetActorLocation()).GetSafeNormal2D(), 1.f);
			Arena.Tick(1.f / 60.f);
		}
	}

	const EBushidoStrikeType StandingStrikes[] = {
		EBushidoStrikeType::Jab, EBushidoStrikeType::Cross, EBushidoStrikeType::BodyKick, EBushidoStrikeType::LegKick,
		EBushidoStrikeType::Knee, EBushidoStrikeType::SoccerKick, EBushidoStrikeType::Stomp,
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoContentFighterDataTest, "Bushido.Content.FighterData", BushidoTest::Flags)
bool FBushidoContentFighterDataTest::RunTest(const FString&)
{
	using namespace BushidoContentTest;
	TSet<const USkeletalMesh*> Bodies;

	for (const TCHAR* Path : FighterPaths)
	{
		const UBushidoFighterData* Data = Load(Path);
		if (!TestNotNull(FString::Printf(TEXT("Carrega %s"), Path), Data))
		{
			continue;
		}
		const FString Name = Data->GetName();
		const USkeletalMesh* Mesh = Data->Mesh.LoadSynchronous();
		if (!TestNotNull(FString::Printf(TEXT("%s: malha animada (Manny)"), *Name), Mesh))
		{
			continue;
		}
		const USkeleton* Skeleton = Mesh->GetSkeleton();

		TestNotNull(FString::Printf(TEXT("%s: blendspace de locomocao"), *Name), Data->LocomotionBlendSpace.LoadSynchronous());
		TestNotNull(FString::Printf(TEXT("%s: montagem de knockdown"), *Name), Data->KnockdownMontage.LoadSynchronous());
		TestNotNull(FString::Printf(TEXT("%s: montagem de reacao ao golpe"), *Name), Data->HitReactMontage.LoadSynchronous());

		// MetaHuman
		const USkeletalMesh* Body = Data->MetaHumanBody.LoadSynchronous();
		TestNotNull(FString::Printf(TEXT("%s: corpo MetaHuman"), *Name), Body);
		TestNotNull(FString::Printf(TEXT("%s: rosto MetaHuman"), *Name), Data->MetaHumanFace.LoadSynchronous());
		TestNotNull(FString::Printf(TEXT("%s: retargeter Manny->MetaHuman"), *Name), Data->MetaHumanRetargeter.LoadSynchronous());
		if (Body)
		{
			TestFalse(FString::Printf(TEXT("%s: corpo MetaHuman diferente do outro lutador"), *Name), Bodies.Contains(Body));
			Bodies.Add(Body);
		}

		// Golpes: montagem no esqueleto certo e frame data dentro do clipe
		for (const EBushidoStrikeType Type : StandingStrikes)
		{
			const FString Strike = FString::Printf(TEXT("%s/%s"), *Name, *UEnum::GetValueAsString(Type).RightChop(20));
			const UAnimMontage* Montage = Data->GetStrikeMontage(Type).LoadSynchronous();
			const FBushidoStrikeSpec* Spec = Data->StrikeOverrides.Find(Type);
			if (!TestNotNull(Strike + TEXT(": montagem"), Montage) || !TestNotNull(Strike + TEXT(": frame data (StrikeOverrides)"), Spec))
			{
				continue;
			}
			TestTrue(Strike + TEXT(": montagem no esqueleto do Manny"), Montage->GetSkeleton() == Skeleton);
			TestTrue(Strike + TEXT(": janela ativa comeca antes de terminar"), Spec->ActiveStart < Spec->ActiveEnd);
			TestTrue(Strike + TEXT(": tem recuperacao"), Spec->Recovery > 0.f);
			TestTrue(Strike + TEXT(": custa stamina"), Spec->StaminaCost > 0.f);
			TestTrue(Strike + TEXT(": regiao de dano definida"), Spec->Region.IsValid());
			TestTrue(Strike + FString::Printf(TEXT(": osso %s existe no Manny"), *Spec->HitBone.ToString()),
				Mesh->GetRefSkeleton().FindBoneIndex(Spec->HitBone) != INDEX_NONE);

			// O impacto (meio da janela ativa, em tempo de jogo) tem que cair dentro do clipe.
			const float Length = Montage->GetPlayLength();
			const float ImpactInClip = Spec->MontageStartTime + Spec->MontagePlayRate * (Spec->ActiveStart + Spec->ActiveEnd) * 0.5f;
			TestTrue(Strike + FString::Printf(TEXT(": inicio %.2f s dentro do clipe (%.2f s)"), Spec->MontageStartTime, Length), Spec->MontageStartTime < Length);
			TestTrue(Strike + FString::Printf(TEXT(": impacto %.2f s dentro do clipe (%.2f s)"), ImpactInClip, Length), ImpactInClip <= Length);
		}
		if (Data->UpkickMontage.IsNull())
		{
			AddWarning(FString::Printf(TEXT("%s: pedalada ainda sem montagem (usa so o frame data)"), *Name));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoContentMetaHumanSpawnTest, "Bushido.Content.MetaHumanSpawn", BushidoTest::Flags)
bool FBushidoContentMetaHumanSpawnTest::RunTest(const FString&)
{
	using namespace BushidoContentTest;
	UBushidoFighterData* DataA = Load(FighterPaths[0]);
	UBushidoFighterData* DataB = Load(FighterPaths[1]);
	if (!TestNotNull(TEXT("DataAssets"), DataA) || !TestNotNull(TEXT("DataAssets"), DataB))
	{
		return false;
	}
	BushidoTest::FArena Arena(100.f, DataA, DataB);
	Arena.Tick(0.5f);

	for (const ABushidoFighter* F : { Arena.A, Arena.B })
	{
		const UBushidoFighterData* Data = F->GetDataOrDefault();
		TArray<USkeletalMeshComponent*> Meshes;
		F->GetComponents(Meshes);
		bool bBodyVisible = false;
		for (const USkeletalMeshComponent* C : Meshes)
		{
			bBodyVisible |= C->GetSkeletalMeshAsset() == Data->MetaHumanBody.Get() && C->IsVisible();
		}
		TestTrue(FString::Printf(TEXT("%s: corpo MetaHuman visivel"), *F->GetName()), bBodyVisible);
		TestTrue(FString::Printf(TEXT("%s: Manny animando (hitbox)"), *F->GetName()), F->GetMesh()->GetAnimInstance() != nullptr);
		TestEqual(FString::Printf(TEXT("%s: stamina do DataAsset"), *F->GetName()), BushidoTest::FArena::Stamina(F), Data->MaxStamina);
	}
	return true;
}

namespace BushidoContentTest
{
	struct FCase { EBushidoStrikeType Type; EBushidoStrikeType Button; bool bTargetDowned; float Distance = FightDistance; };

	/**
	 * Cada golpe sozinho, com animacao e osso de verdade: o osso tem que chegar no oponente.
	 * Mede a menor folga entre a esfera do golpe e a area de acerto na janela ativa (para calibrar alcance).
	 * Golpes de chao: oponente derrubado antes, o botao e o do chute (contexto) e o atacante anda ate o corpo.
	 */
	void CheckStrikes(FAutomationTestBase& Test, UBushidoFighterData* DataA, UBushidoFighterData* DataB, TArrayView<const FCase> Cases)
	{
		for (const FCase& Case : Cases)
		{
			const EBushidoStrikeType Type = Case.Type;
			BushidoTest::FArena Arena(Case.Distance, DataA, DataB, true);
			Arena.Tick(0.3f);
			if (Case.bTargetDowned)
			{
				Arena.B->EnterDowned();
				Arena.Tick(1.2f);
				const USkeletalMeshComponent* BodyMesh = Arena.B->GetMesh();
				const float Canvas = BodyMesh->GetComponentLocation().Z;
				const float PelvisHeight = BodyMesh->GetSocketLocation(TEXT("pelvis")).Z - Canvas;
				const float HeadHeight = BodyMesh->GetSocketLocation(TEXT("head")).Z - Canvas;
				Test.TestTrue(FString::Printf(TEXT("Caido deitado na lona (quadril %.0f cm, cabeca %.0f cm)"), PelvisHeight, HeadHeight),
					PelvisHeight < 35.f && HeadHeight < 50.f);
				Test.AddInfo(FString::Printf(TEXT("%s: caido, capsula andou %.0f cm com a queda; corpo (pelvis) a %.0f cm do atacante"),
					*UEnum::GetValueAsString(Case.Type).RightChop(20), FVector::Dist2D(Arena.B->GetActorLocation(), FVector(FightDistance, 0.f, 0.f)),
					FVector::Dist2D(Arena.B->GetMesh()->GetSocketLocation(TEXT("pelvis")), Arena.A->GetActorLocation())));
				Approach(Arena, GroundDistance);
			}
			const float Before = BushidoTest::FArena::Health(Arena.B);
			const FBushidoStrikeSpec Spec = *DataA->StrikeOverrides.Find(Type);
			const bool bStarted = Arena.A->HandleStrikeInput(Case.Button);

			float BestGap = TNumericLimits<float>::Max();
			float BestTime = 0.f;
			FString BestPose;
			for (float T = 0.f; T < 1.5f; T += 1.f / 60.f)
			{
				const float Gap = Arena.B->GetHurtGap(Arena.A->GetStrikePoint(Spec), Spec.HitRadius);
				if (T >= Spec.ActiveStart && T <= Spec.ActiveEnd && Gap < BestGap)
				{
					BestGap = Gap;
					BestTime = T;
					if (Case.bTargetDowned)
					{
						const USkeletalMeshComponent* BM = Arena.B->GetMesh();
						BestPose = FString::Printf(TEXT("A %s | golpe %s | B %s | pelvis %s | head %s | calf_l %s"),
							*Arena.A->GetActorLocation().ToCompactString(), *Arena.A->GetStrikePoint(Spec).ToCompactString(),
							*Arena.B->GetActorLocation().ToCompactString(), *BM->GetSocketLocation(TEXT("pelvis")).ToCompactString(),
							*BM->GetSocketLocation(TEXT("head")).ToCompactString(), *BM->GetSocketLocation(TEXT("calf_l")).ToCompactString());
					}
				}
				Arena.Tick(1.f / 60.f);
			}
			const FString Strike = UEnum::GetValueAsString(Type).RightChop(20);
			Test.TestTrue(Strike + TEXT(": saiu"), bStarted);
			Test.AddInfo(FString::Printf(TEXT("%s: consciencia %.1f -> %.1f; menor folga na janela ativa %.1f cm aos %.2f s (negativo = encostou)"),
				*Strike, Before, BushidoTest::FArena::Health(Arena.B), BestGap, BestTime));
			if (!BestPose.IsEmpty())
			{
				Test.AddInfo(Strike + TEXT(" posicoes: ") + BestPose);
			}
			const bool bHit = BushidoTest::FArena::Health(Arena.B) < Before;
			Test.TestTrue(Strike + TEXT(": acertou com a animacao real"), bHit);
		}
	}

	bool LoadPair(FAutomationTestBase& Test, UBushidoFighterData*& DataA, UBushidoFighterData*& DataB)
	{
		DataA = Load(FighterPaths[0]);
		DataB = Load(FighterPaths[1]);
		return Test.TestNotNull(TEXT("DataAssets"), DataA) && Test.TestNotNull(TEXT("DataAssets"), DataB);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoContentRealStandingTest, "Bushido.Content.RealFight.Standing", BushidoTest::Flags)
bool FBushidoContentRealStandingTest::RunTest(const FString&)
{
	using namespace BushidoContentTest;
	UBushidoFighterData* DataA = nullptr;
	UBushidoFighterData* DataB = nullptr;
	if (!LoadPair(*this, DataA, DataB))
	{
		return false;
	}
	const FCase Cases[] = {
		{ EBushidoStrikeType::Jab, EBushidoStrikeType::Jab, false }, { EBushidoStrikeType::Cross, EBushidoStrikeType::Cross, false },
		{ EBushidoStrikeType::BodyKick, EBushidoStrikeType::BodyKick, false }, { EBushidoStrikeType::LegKick, EBushidoStrikeType::LegKick, false },
		{ EBushidoStrikeType::Knee, EBushidoStrikeType::Knee, false }, { EBushidoStrikeType::HighKick, EBushidoStrikeType::HighKick, false },
	};
	// Os dois estilos de luta (cada DataAsset tem os seus chutes): A ataca B e depois B ataca A.
	AddInfo(TEXT("--- estilo do lutador A ---"));
	CheckStrikes(*this, DataA, DataB, Cases);
	AddInfo(TEXT("--- estilo do oponente ---"));
	CheckStrikes(*this, DataB, DataA, Cases);
	return true;
}

// Golpes curtos (variacoes com a guarda alta; ADR 0009): gancho, uppercut e cotovelada a curta distancia.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoContentRealCloseTest, "Bushido.Content.RealFight.CloseRange", BushidoTest::Flags)
bool FBushidoContentRealCloseTest::RunTest(const FString&)
{
	using namespace BushidoContentTest;
	UBushidoFighterData* DataA = nullptr;
	UBushidoFighterData* DataB = nullptr;
	if (!LoadPair(*this, DataA, DataB))
	{
		return false;
	}
	const FCase Cases[] = {
		{ EBushidoStrikeType::Hook, EBushidoStrikeType::Hook, false, CloseDistance },
		{ EBushidoStrikeType::Uppercut, EBushidoStrikeType::Uppercut, false, CloseDistance },
		{ EBushidoStrikeType::Elbow, EBushidoStrikeType::Elbow, false, CloseDistance },
	};
	CheckStrikes(*this, DataA, DataB, Cases);
	CheckStrikes(*this, DataB, DataA, Cases);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoContentRealGroundTest, "Bushido.Content.RealFight.GroundGame", BushidoTest::Flags)
bool FBushidoContentRealGroundTest::RunTest(const FString&)
{
	using namespace BushidoContentTest;
	UBushidoFighterData* DataA = nullptr;
	UBushidoFighterData* DataB = nullptr;
	if (!LoadPair(*this, DataA, DataB))
	{
		return false;
	}
	const FCase Cases[] = {
		{ EBushidoStrikeType::Stomp, EBushidoStrikeType::LegKick, true }, { EBushidoStrikeType::SoccerKick, EBushidoStrikeType::BodyKick, true },
		{ EBushidoStrikeType::GroundPunch, EBushidoStrikeType::Jab, true },
	};
	CheckStrikes(*this, DataA, DataB, Cases);

	// Luta inteira apertando botoes como um jogador: combo em pe, pisao/tiro de meta (pelo contexto
	// dos chutes) quando o oponente cai. Como um jogador de verdade, so aperta se tiver stamina para o golpe.
	BushidoTest::FArena Arena(FightDistance, DataA, DataB, true);
	const EBushidoStrikeType Standing[] = { EBushidoStrikeType::Jab, EBushidoStrikeType::Cross, EBushidoStrikeType::LegKick, EBushidoStrikeType::BodyKick };
	const EBushidoStrikeType Ground[] = { EBushidoStrikeType::LegKick, EBushidoStrikeType::BodyKick };
	int32 Presses = 0;
	int32 Knockdowns = 0;
	float Elapsed = 0.f;
	constexpr float PressEvery = 0.25f;
	constexpr float MaxFight = 120.f;
	bool bWasDowned = false;
	while (Elapsed < MaxFight && !Arena.B->IsKnockedOut())
	{
		const bool bDowned = Arena.B->IsDowned();
		Knockdowns += (bDowned && !bWasDowned) ? 1 : 0;
		bWasDowned = bDowned;
		if (bDowned)
		{
			Approach(Arena, GroundDistance);
		}
		const EBushidoStrikeType Button = bDowned ? Ground[Presses % 2] : Standing[Presses % UE_ARRAY_COUNT(Standing)];
		const EBushidoStrikeType Resolved = FBushidoInputRules::ResolveContextualStrike(Button, false, bDowned);
		const FBushidoStrikeSpec* Spec = DataA->StrikeOverrides.Find(Resolved);
		if (Spec && BushidoTest::FArena::Stamina(Arena.A) >= Spec->StaminaCost)
		{
			Arena.A->HandleStrikeInput(Button);
			++Presses;
		}
		Arena.Tick(PressEvery);
		Elapsed += PressEvery;
	}
	AddInfo(FString::Printf(TEXT("Luta simulada: %d botoes, %.1f s, %d knockdowns, nocaute=%d, stamina final de A %.0f"), Presses, Elapsed,
		Knockdowns, Arena.B->IsKnockedOut() ? 1 : 0, BushidoTest::FArena::Stamina(Arena.A)));
	TestTrue(TEXT("Oponente foi ao chao"), Knockdowns > 0);
	TestTrue(TEXT("Luta termina em nocaute em menos de 2 min"), Arena.B->IsKnockedOut());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
