#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BushidoTestArena.h"
#include "Input/BushidoInputTypes.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/Package.h"

// ---------------------------------------------------------------- regras puras

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputContextTest, "Bushido.Input.Rules.ContextualStrike", BushidoTest::Flags)
bool FBushidoInputContextTest::RunTest(const FString&)
{
	using E = EBushidoStrikeType;
	auto R = &FBushidoInputRules::ResolveContextualStrike;
	TestTrue(TEXT("Em pe, sem contexto: chute baixo e chute baixo"), R(E::LegKick, false, false) == E::LegKick);
	TestTrue(TEXT("Oponente caido: chute baixo vira pisao"), R(E::LegKick, false, true) == E::Stomp);
	TestTrue(TEXT("Oponente caido: chute no corpo vira tiro de meta"), R(E::BodyKick, false, true) == E::SoccerKick);
	TestTrue(TEXT("Oponente caido: jab vira soco de cima"), R(E::Jab, false, true) == E::GroundPunch);
	TestTrue(TEXT("Oponente caido: direto vira soco de cima"), R(E::Cross, false, true) == E::GroundPunch);
	TestTrue(TEXT("Em pe, sem contexto: jab continua jab"), R(E::Jab, false, false) == E::Jab);
	TestTrue(TEXT("Oponente caido: joelhada continua joelhada"), R(E::Knee, false, true) == E::Knee);
	TestTrue(TEXT("Eu caido: chute vira pedalada"), R(E::BodyKick, true, false) == E::Upkick);
	TestTrue(TEXT("Eu caido: chute baixo vira pedalada"), R(E::LegKick, true, true) == E::Upkick);
	TestTrue(TEXT("Eu caido: atalho do tiro de meta vira pedalada"), R(E::SoccerKick, true, false) == E::Upkick);
	TestTrue(TEXT("Eu caido: soco nao vira chute"), R(E::Cross, true, false) == E::Cross);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputVariantTest, "Bushido.Input.Rules.Variant", BushidoTest::Flags)
bool FBushidoInputVariantTest::RunTest(const FString&)
{
	using E = EBushidoStrikeType;
	auto V = &FBushidoInputRules::ResolveVariant;
	TestTrue(TEXT("Sem guarda alta: jab e jab"), V(E::Jab, false) == E::Jab);
	TestTrue(TEXT("Guarda alta + jab = gancho"), V(E::Jab, true) == E::Hook);
	TestTrue(TEXT("Guarda alta + direto = uppercut"), V(E::Cross, true) == E::Uppercut);
	TestTrue(TEXT("Guarda alta + joelhada = cotovelada"), V(E::Knee, true) == E::Elbow);
	TestTrue(TEXT("Guarda alta + chute no corpo = chute alto"), V(E::BodyKick, true) == E::HighKick);
	TestTrue(TEXT("Guarda alta + chute baixo = chute baixo"), V(E::LegKick, true) == E::LegKick);
	// Contexto depois da variacao: chute alto no caido vira tiro de meta; caido, vira pedalada.
	auto R = &FBushidoInputRules::ResolveContextualStrike;
	TestTrue(TEXT("Chute alto com oponente caido vira tiro de meta"), R(V(E::BodyKick, true), false, true) == E::SoccerKick);
	TestTrue(TEXT("Chute alto estando caido vira pedalada"), R(V(E::BodyKick, true), true, false) == E::Upkick);
	TestTrue(TEXT("Gancho com oponente caido vira soco de cima"), R(V(E::Jab, true), false, true) == E::GroundPunch);
	TestTrue(TEXT("Cotovelada com oponente caido continua cotovelada (nao acerta caido)"), R(V(E::Knee, true), false, true) == E::Elbow);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputBufferTest, "Bushido.Input.Rules.Buffer", BushidoTest::Flags)
bool FBushidoInputBufferTest::RunTest(const FString&)
{
	FBushidoInputBuffer Buffer;
	EBushidoStrikeType Out = EBushidoStrikeType::Jab;
	TestFalse(TEXT("Vazio nao entrega nada"), Buffer.Consume(1.0, 0.2, Out));

	Buffer.Push(EBushidoStrikeType::Cross, 1.0);
	TestTrue(TEXT("Dentro da janela entrega"), Buffer.Consume(1.15, 0.2, Out));
	TestTrue(TEXT("Entrega o golpe guardado"), Out == EBushidoStrikeType::Cross);
	TestFalse(TEXT("Entrega uma vez so"), Buffer.Consume(1.16, 0.2, Out));

	Buffer.Push(EBushidoStrikeType::Jab, 2.0);
	Buffer.Push(EBushidoStrikeType::Knee, 2.05);
	TestTrue(TEXT("O ultimo botao vence"), Buffer.Consume(2.1, 0.2, Out) && Out == EBushidoStrikeType::Knee);

	Buffer.Push(EBushidoStrikeType::Jab, 3.0);
	TestFalse(TEXT("Fora da janela e descartado"), Buffer.Consume(3.5, 0.2, Out));
	TestFalse(TEXT("Descartado nao volta"), Buffer.HasPending());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputRumbleTest, "Bushido.Input.Rules.Rumble", BushidoTest::Flags)
bool FBushidoInputRumbleTest::RunTest(const FString&)
{
	const float Jab = FBushidoInputRules::HitRumbleIntensity(5.f, false);
	const float Soccer = FBushidoInputRules::HitRumbleIntensity(18.f, false);
	TestTrue(TEXT("Golpe mais forte vibra mais"), Soccer > Jab);
	TestTrue(TEXT("Bloqueado vibra menos"), FBushidoInputRules::HitRumbleIntensity(18.f, true) < Soccer);
	TestTrue(TEXT("Golpe fraco ainda se sente"), Jab >= 0.15f);
	TestTrue(TEXT("Nunca passa de 1"), FBushidoInputRules::HitRumbleIntensity(500.f, false) <= 1.f);
	return true;
}

// ---------------------------------------------------------------- mapeamento do controle

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputGamepadMappingTest, "Bushido.Input.GamepadMapping", BushidoTest::Flags)
bool FBushidoInputGamepadMappingTest::RunTest(const FString&)
{
	// Pacote novo a cada execucao: as acoes tem nome fixo e nao podem colidir com as de uma rodada anterior.
	UPackage* Outer = CreatePackage(*MakeUniqueObjectName(nullptr, UPackage::StaticClass(), TEXT("/Temp/BushidoInputTest")).ToString());
	const FBushidoDefaultInput Input = FBushidoDefaultInput::Build(Outer, 0.25f);
	if (!TestNotNull(TEXT("Mapeamento criado"), Input.Mapping))
	{
		return false;
	}

	TMap<const UInputAction*, TArray<FKey>> PadKeys;
	TMap<FKey, const UInputAction*> PadOwner;
	bool bStickHasDeadZone = false;
	bool bNoPadConflict = true;
	for (const FEnhancedActionKeyMapping& M : Input.Mapping->GetMappings())
	{
		if (!M.Key.IsGamepadKey())
		{
			continue;
		}
		PadKeys.FindOrAdd(M.Action.Get()).Add(M.Key);
		if (const UInputAction** Existing = PadOwner.Find(M.Key); Existing && *Existing != M.Action.Get())
		{
			AddError(FString::Printf(TEXT("Botao %s ligado a duas acoes"), *M.Key.ToString()));
			bNoPadConflict = false;
		}
		PadOwner.Add(M.Key, M.Action.Get());
		if (M.Key == EKeys::Gamepad_Left2D)
		{
			for (const TObjectPtr<UInputModifier>& Mod : M.Modifiers)
			{
				if (const UInputModifierDeadZone* DZ = Cast<UInputModifierDeadZone>(Mod.Get()))
				{
					bStickHasDeadZone = DZ->Type == EDeadZoneType::Radial && FMath::IsNearlyEqual(DZ->LowerThreshold, 0.25f);
				}
			}
		}
	}
	TestTrue(TEXT("Nenhum botao do controle faz duas coisas"), bNoPadConflict);
	TestTrue(TEXT("Analogico esquerdo com zona morta radial"), bStickHasDeadZone);
	TestTrue(TEXT("Mover pelo analogico"), PadKeys.FindRef(Input.Move).Contains(EKeys::Gamepad_Left2D));
	TestEqual(TEXT("Mover tambem pelo direcional (4 direcoes)"), PadKeys.FindRef(Input.Move).Num(), 5);
	TestTrue(TEXT("Guarda alta no controle"), PadKeys.FindRef(Input.GuardHigh).Num() > 0);
	TestTrue(TEXT("Guarda baixa no controle"), PadKeys.FindRef(Input.GuardLow).Num() > 0);
	TestFalse(TEXT("LT fica livre para o grappling"), PadOwner.Contains(EKeys::Gamepad_LeftTrigger));

	// Todo golpe tem que sair pelo controle: direto num botao, pelo contexto ou com a guarda alta (variacao; ADR 0009).
	const UEnum* StrikeEnum = StaticEnum<EBushidoStrikeType>();
	for (int32 i = 0; i < StrikeEnum->NumEnums() - 1; ++i)
	{
		const EBushidoStrikeType Wanted = static_cast<EBushidoStrikeType>(StrikeEnum->GetValueByIndex(i));
		bool bReachable = false;
		for (const TPair<EBushidoStrikeType, UInputAction*>& Pair : Input.Strikes)
		{
			if (PadKeys.FindRef(Pair.Value).Num() == 0)
			{
				continue;
			}
			for (const bool bModifier : { false, true })
			{
				for (const bool bSelfDown : { false, true })
				{
					for (const bool bOppDown : { false, true })
					{
						bReachable |= FBushidoInputRules::ResolveContextualStrike(
							FBushidoInputRules::ResolveVariant(Pair.Key, bModifier), bSelfDown, bOppDown) == Wanted;
					}
				}
			}
		}
		TestTrue(FString::Printf(TEXT("%s alcancavel no controle"), *StrikeEnum->GetNameStringByIndex(i)), bReachable);
	}
	return true;
}

// ---------------------------------------------------------------- no mundo (caminho do botao)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputBufferedComboTest, "Bushido.Input.World.BufferedCombo", BushidoTest::Flags)
bool FBushidoInputBufferedComboTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	TestTrue(TEXT("Jab sai pelo botao"), Arena.A->HandleStrikeInput(EBushidoStrikeType::Jab));
	Arena.Tick(0.30f);
	// Jab dura 0,40 s; o direto apertado aos 0,30 s fica no buffer (janela 0,2 s) e sai logo depois.
	TestFalse(TEXT("Direto apertado durante o jab nao sai na hora"), Arena.A->HandleStrikeInput(EBushidoStrikeType::Cross));
	Arena.Tick(1.0f);
	TestEqual(TEXT("Jab + direto do buffer acertaram (5 + 9)"), BushidoTest::FArena::Health(Arena.B), 86.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputBufferExpiresTest, "Bushido.Input.World.BufferExpires", BushidoTest::Flags)
bool FBushidoInputBufferExpiresTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	Arena.A->HandleStrikeInput(EBushidoStrikeType::Jab);
	Arena.Tick(0.05f);
	// Apertado cedo demais (0,35 s antes do fim do jab, janela de 0,2 s): descartado, sem golpe fantasma.
	Arena.A->HandleStrikeInput(EBushidoStrikeType::Cross);
	Arena.Tick(1.0f);
	TestEqual(TEXT("So o jab acertou"), BushidoTest::FArena::Health(Arena.B), 95.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBushidoInputContextWorldTest, "Bushido.Input.World.ContextualGroundStrikes", BushidoTest::Flags)
bool FBushidoInputContextWorldTest::RunTest(const FString&)
{
	BushidoTest::FArena Arena;
	Arena.B->EnterDowned();
	TestEqual(TEXT("Caido com 20%"), BushidoTest::FArena::Health(Arena.B), 20.f);

	TestTrue(TEXT("Botao do chute baixo com oponente caido sai"), Arena.A->HandleStrikeInput(EBushidoStrikeType::LegKick));
	Arena.Tick(1.0f);
	TestEqual(TEXT("Saiu o pisao (14), nao o chute baixo (7)"), BushidoTest::FArena::Health(Arena.B), 6.f);

	TestTrue(TEXT("Botao do chute no corpo com oponente caido sai"), Arena.A->HandleStrikeInput(EBushidoStrikeType::BodyKick));
	Arena.Tick(1.0f);
	TestTrue(TEXT("Tiro de meta nocauteia"), Arena.B->IsKnockedOut());

	BushidoTest::FArena Arena3;
	Arena3.B->EnterDowned();
	TestTrue(TEXT("Botao do jab com oponente caido sai"), Arena3.A->HandleStrikeInput(EBushidoStrikeType::Jab));
	Arena3.Tick(1.0f);
	TestEqual(TEXT("Saiu o soco de cima (8), nao o jab (que nao acerta caido)"), BushidoTest::FArena::Health(Arena3.B), 12.f);

	BushidoTest::FArena Arena2;
	Arena2.A->EnterDowned();
	TestTrue(TEXT("Caido, botao de chute vira pedalada"), Arena2.A->HandleStrikeInput(EBushidoStrikeType::LegKick));
	Arena2.Tick(0.6f);
	TestEqual(TEXT("Pedalada tira 8"), BushidoTest::FArena::Health(Arena2.B), 92.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
