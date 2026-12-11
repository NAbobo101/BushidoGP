#include "Input/BushidoInputTypes.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

// ---------------------------------------------------------------- buffer

void FBushidoInputBuffer::Push(EBushidoStrikeType Type, double Now)
{
	Pending = Type;
	PressedAt = Now;
	bHasPending = true;
}

bool FBushidoInputBuffer::Consume(double Now, double Window, EBushidoStrikeType& OutType)
{
	if (!bHasPending)
	{
		return false;
	}
	bHasPending = false;
	if (Now - PressedAt > Window + KINDA_SMALL_NUMBER)
	{
		return false;
	}
	OutType = Pending;
	return true;
}

// ---------------------------------------------------------------- regras

EBushidoStrikeType FBushidoInputRules::ResolveContextualStrike(EBushidoStrikeType Requested, bool bSelfDowned, bool bOpponentDowned)
{
	const bool bIsKick = Requested == EBushidoStrikeType::BodyKick || Requested == EBushidoStrikeType::LegKick
		|| Requested == EBushidoStrikeType::SoccerKick || Requested == EBushidoStrikeType::Stomp || Requested == EBushidoStrikeType::Upkick
		|| Requested == EBushidoStrikeType::HighKick;

	if (bSelfDowned)
	{
		return bIsKick ? EBushidoStrikeType::Upkick : Requested;
	}
	if (bOpponentDowned)
	{
		if (Requested == EBushidoStrikeType::LegKick)
		{
			return EBushidoStrikeType::Stomp;
		}
		if (Requested == EBushidoStrikeType::BodyKick || Requested == EBushidoStrikeType::HighKick)
		{
			return EBushidoStrikeType::SoccerKick;
		}
		// Socos (inclusive gancho/uppercut) viram soco de cima no caido (ADR 0010).
		if (Requested == EBushidoStrikeType::Jab || Requested == EBushidoStrikeType::Cross
			|| Requested == EBushidoStrikeType::Hook || Requested == EBushidoStrikeType::Uppercut)
		{
			return EBushidoStrikeType::GroundPunch;
		}
	}
	return Requested;
}

EBushidoStrikeType FBushidoInputRules::ResolveVariant(EBushidoStrikeType Requested, bool bModifier)
{
	if (!bModifier)
	{
		return Requested;
	}
	switch (Requested)
	{
	case EBushidoStrikeType::Jab: return EBushidoStrikeType::Hook;
	case EBushidoStrikeType::Cross: return EBushidoStrikeType::Uppercut;
	case EBushidoStrikeType::Knee: return EBushidoStrikeType::Elbow;
	case EBushidoStrikeType::BodyKick: return EBushidoStrikeType::HighKick;
	default: return Requested;
	}
}

float FBushidoInputRules::HitRumbleIntensity(float Damage, bool bBlocked)
{
	const float Base = FMath::Clamp(Damage / 20.f, 0.15f, 1.f);
	return bBlocked ? Base * 0.4f : Base;
}

// ---------------------------------------------------------------- mapeamento padrao

FBushidoDefaultInput FBushidoDefaultInput::Build(UObject* Outer, float StickDeadZone)
{
	FBushidoDefaultInput R;
	R.Move = NewObject<UInputAction>(Outer, TEXT("IA_Move_Runtime"));
	R.Move->ValueType = EInputActionValueType::Axis2D;
	R.GuardHigh = NewObject<UInputAction>(Outer, TEXT("IA_GuardHigh_Runtime"));
	R.GuardLow = NewObject<UInputAction>(Outer, TEXT("IA_GuardLow_Runtime"));
	R.Mapping = NewObject<UInputMappingContext>(Outer, TEXT("IMC_Fighter_Runtime"));
	UInputMappingContext* IMC = R.Mapping;

	auto Swizzle = [IMC]() { UInputModifierSwizzleAxis* M = NewObject<UInputModifierSwizzleAxis>(IMC); M->Order = EInputAxisSwizzle::YXZ; return M; };
	auto Negate = [IMC]() { return NewObject<UInputModifierNegate>(IMC); };

	// Mover: analogico esquerdo (com zona morta radial) e direcional digital; WASD no teclado.
	{
		FEnhancedActionKeyMapping& Stick = IMC->MapKey(R.Move, EKeys::Gamepad_Left2D);
		UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(IMC);
		DeadZone->LowerThreshold = FMath::Clamp(StickDeadZone, 0.f, 0.9f);
		DeadZone->UpperThreshold = 1.f;
		DeadZone->Type = EDeadZoneType::Radial;
		Stick.Modifiers.Add(DeadZone);
	}
	const FKey Up[] = { EKeys::W, EKeys::Gamepad_DPad_Up };
	const FKey Down[] = { EKeys::S, EKeys::Gamepad_DPad_Down };
	const FKey Left[] = { EKeys::A, EKeys::Gamepad_DPad_Left };
	const FKey Right[] = { EKeys::D, EKeys::Gamepad_DPad_Right };
	for (const FKey& K : Up)
	{
		IMC->MapKey(R.Move, K).Modifiers.Add(Swizzle());
	}
	for (const FKey& K : Down)
	{
		FEnhancedActionKeyMapping& M = IMC->MapKey(R.Move, K);
		M.Modifiers.Add(Swizzle());
		M.Modifiers.Add(Negate());
	}
	for (const FKey& K : Left)
	{
		IMC->MapKey(R.Move, K).Modifiers.Add(Negate());
	}
	for (const FKey& K : Right)
	{
		IMC->MapKey(R.Move, K);
	}

	// Guarda nos ombros (segurar com o indicador enquanto o polegar golpeia).
	IMC->MapKey(R.GuardHigh, EKeys::Gamepad_RightShoulder);
	IMC->MapKey(R.GuardHigh, EKeys::LeftShift);
	IMC->MapKey(R.GuardLow, EKeys::Gamepad_LeftShoulder);
	IMC->MapKey(R.GuardLow, EKeys::LeftControl);

	// Golpes: maos em cima (X/Y), pernas em baixo (A/B), joelhada no gatilho.
	// Tiro de meta, pisao e pedalada sao contextuais (FBushidoInputRules); F e V ficam como atalho no teclado.
	// LT fica livre para o clinch/grappling da Fase 2. Com RB (guarda alta) segurado, X/Y/B/RT viram
	// gancho/uppercut/chute alto/cotovelada (FBushidoInputRules::ResolveVariant; ADR 0009).
	struct FKeyBind { EBushidoStrikeType Type; FKey Pad; FKey Keyboard; FKey Extra; };
	const FKeyBind Binds[] = {
		{ EBushidoStrikeType::Jab,        EKeys::Gamepad_FaceButton_Left,   EKeys::J, EKeys::LeftMouseButton },
		{ EBushidoStrikeType::Cross,      EKeys::Gamepad_FaceButton_Top,    EKeys::K, EKeys::RightMouseButton },
		{ EBushidoStrikeType::LegKick,    EKeys::Gamepad_FaceButton_Bottom, EKeys::Q, EKeys::Invalid },
		{ EBushidoStrikeType::BodyKick,   EKeys::Gamepad_FaceButton_Right,  EKeys::L, EKeys::Invalid },
		{ EBushidoStrikeType::Knee,       EKeys::Gamepad_RightTrigger,      EKeys::E, EKeys::Invalid },
		{ EBushidoStrikeType::SoccerKick, EKeys::Invalid,                   EKeys::F, EKeys::Invalid },
		{ EBushidoStrikeType::Stomp,      EKeys::Invalid,                   EKeys::V, EKeys::Invalid },
	};
	for (const FKeyBind& Bind : Binds)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, *FString::Printf(TEXT("IA_Strike_%s_Runtime"), *UEnum::GetValueAsString(Bind.Type).RightChop(20)));
		R.Strikes.Add(Bind.Type, Action);
		for (const FKey& K : { Bind.Pad, Bind.Keyboard, Bind.Extra })
		{
			if (K.IsValid())
			{
				IMC->MapKey(Action, K);
			}
		}
	}
	return R;
}
