#include "Fighters/BushidoFighter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/BlendSpace.h"
#include "Animation/BushidoFighterAnimInstance.h"
#include "Animation/BushidoRetargetAnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Combat/BushidoDamageEffect.h"
#include "Combat/BushidoGA_Strike.h"
#include "Combat/BushidoStaminaCostEffect.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/BushidoGameplayTags.h"
#include "Core/BushidoLog.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Fighters/BushidoFighterData.h"
#include "Fighters/BushidoVitalsAttributeSet.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Retargeter/IKRetargeter.h"
#include "TimerManager.h"

ABushidoFighter::ABushidoFighter()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	Vitals = CreateDefaultSubobject<UBushidoVitalsAttributeSet>(TEXT("Vitals"));

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = false;
	Move->bUseControllerDesiredRotation = false;
	Move->bRunPhysicsWithNoController = true;
	Move->MaxWalkSpeed = 260.f;
	Move->BrakingDecelerationWalking = 2000.f;

	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	MetaHumanBody = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MetaHumanBody"));
	MetaHumanBody->SetupAttachment(GetMesh());
	MetaHumanBody->SetVisibility(false);
	MetaHumanBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MetaHumanFace = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MetaHumanFace"));
	MetaHumanFace->SetupAttachment(MetaHumanBody);
	MetaHumanFace->SetVisibility(false);
	MetaHumanFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.f;
	CameraBoom->SocketOffset = FVector(0.f, 90.f, 70.f);
	CameraBoom->SetRelativeRotation(FRotator(-12.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

UAbilitySystemComponent* ABushidoFighter::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

const UBushidoFighterData* ABushidoFighter::GetDataOrDefault() const
{
	return FighterData ? FighterData.Get() : GetDefault<UBushidoFighterData>();
}

FGameplayTag ABushidoFighter::GetStrikeTag(EBushidoStrikeType Type)
{
	switch (Type)
	{
	case EBushidoStrikeType::Cross: return BushidoTags::Ability_Strike_Punch_Cross;
	case EBushidoStrikeType::BodyKick: return BushidoTags::Ability_Strike_Kick_Body;
	case EBushidoStrikeType::LegKick: return BushidoTags::Ability_Strike_Kick_Leg;
	case EBushidoStrikeType::Knee: return BushidoTags::Ability_Strike_Knee;
	case EBushidoStrikeType::SoccerKick: return BushidoTags::Ability_Strike_SoccerKick;
	case EBushidoStrikeType::Stomp: return BushidoTags::Ability_Strike_Stomp;
	case EBushidoStrikeType::Upkick: return BushidoTags::Ability_Defense_Upkick;
	default: return BushidoTags::Ability_Strike_Punch_Jab;
	}
}

// ---------------------------------------------------------------- ciclo de vida

void ABushidoFighter::ApplyVisuals()
{
	const UBushidoFighterData* Data = GetDataOrDefault();
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}
	if (USkeletalMesh* LoadedMesh = Data->Mesh.LoadSynchronous())
	{
		MeshComp->SetSkeletalMeshAsset(LoadedMesh);
		MeshComp->SetRelativeLocationAndRotation(Data->MeshOffset, Data->MeshRotation);
	}

	UBlendSpace* Locomotion = Data->LocomotionBlendSpace.LoadSynchronous();
	UClass* Anim = Data->AnimClass.LoadSynchronous();
	if (!Anim && Locomotion)
	{
		Anim = UBushidoFighterAnimInstance::StaticClass();
	}
	if (Anim)
	{
		MeshComp->SetAnimInstanceClass(Anim);
	}
	if (UBushidoFighterAnimInstance* FighterAnim = Cast<UBushidoFighterAnimInstance>(MeshComp->GetAnimInstance()))
	{
		FighterAnim->LocomotionBlendSpace = Locomotion;
	}

	// MetaHuman: o Manny continua animando (e servindo de hitbox), mas invisivel.
	USkeletalMesh* Body = Data->MetaHumanBody.LoadSynchronous();
	UIKRetargeter* Retargeter = Data->MetaHumanRetargeter.LoadSynchronous();
	if (Body && Retargeter && MeshComp->GetSkeletalMeshAsset())
	{
		MetaHumanBody->SetSkeletalMeshAsset(Body);
		MetaHumanBody->SetAnimInstanceClass(UBushidoRetargetAnimInstance::StaticClass());
		if (UBushidoRetargetAnimInstance* RetargetAnim = Cast<UBushidoRetargetAnimInstance>(MetaHumanBody->GetAnimInstance()))
		{
			RetargetAnim->Retargeter = Retargeter;
		}
		MetaHumanBody->SetVisibility(true);

		if (USkeletalMesh* Face = Data->MetaHumanFace.LoadSynchronous())
		{
			MetaHumanFace->SetSkeletalMeshAsset(Face);
			MetaHumanFace->SetLeaderPoseComponent(MetaHumanBody);
			MetaHumanFace->SetVisibility(true);
		}

		MeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		MeshComp->SetHiddenInGame(true, false);
		MeshComp->SetCastShadow(false);
		UE_LOG(LogBushido, Log, TEXT("%s: MetaHuman %s via %s"), *GetName(), *Body->GetName(), *Retargeter->GetName());
	}
}

void ABushidoFighter::BeginPlay()
{
	ApplyVisuals();
	Super::BeginPlay();
	InitializeAbilitySystem();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StaminaRegenTimer, this, &ABushidoFighter::TickStaminaRegen, StaminaRegenStep, true);
	}
}

void ABushidoFighter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StaminaRegenTimer);
		World->GetTimerManager().ClearTimer(GetUpTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void ABushidoFighter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (AbilitySystem)
	{
		AbilitySystem->InitAbilityActorInfo(this, this);
	}
}

void ABushidoFighter::InitializeAbilitySystem()
{
	if (bAbilitySystemInitialized || !AbilitySystem)
	{
		return;
	}
	bAbilitySystemInitialized = true;

	AbilitySystem->InitAbilityActorInfo(this, this);

	const UBushidoFighterData* Data = GetDataOrDefault();
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetMaxHealthAttribute(), Data->MaxHealth);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Data->MaxHealth);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetMaxStaminaAttribute(), Data->MaxStamina);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), Data->MaxStamina);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaRegenRateAttribute(), Data->StaminaRegenRate);

	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UBushidoVitalsAttributeSet::GetStaminaAttribute())
		.AddUObject(this, &ABushidoFighter::OnStaminaChanged);
	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UBushidoVitalsAttributeSet::GetHealthAttribute())
		.AddUObject(this, &ABushidoFighter::OnHealthChanged);

	if (HasAuthority())
	{
		TArray<TSubclassOf<UBushidoGameplayAbility>> Abilities = Data->DefaultAbilities;
		if (Abilities.Num() == 0)
		{
			Abilities = { UBushidoGA_Jab::StaticClass(), UBushidoGA_Cross::StaticClass(), UBushidoGA_BodyKick::StaticClass(),
				UBushidoGA_LegKick::StaticClass(), UBushidoGA_Knee::StaticClass(), UBushidoGA_SoccerKick::StaticClass(),
				UBushidoGA_Stomp::StaticClass(), UBushidoGA_Upkick::StaticClass() };
		}
		for (const TSubclassOf<UBushidoGameplayAbility>& AbilityClass : Abilities)
		{
			if (AbilityClass)
			{
				AbilitySystem->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
			}
		}
		for (const TSubclassOf<UGameplayEffect>& EffectClass : Data->InitialEffects)
		{
			if (EffectClass)
			{
				FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
				Context.AddSourceObject(this);
				AbilitySystem->BP_ApplyGameplayEffectToSelf(EffectClass, 1.f, Context);
			}
		}
	}

	SetLooseTag(BushidoTags::State_Standing, true);
	RefreshMoveSpeed();
	UE_LOG(LogBushido, Log, TEXT("%s: GAS iniciado (stamina %.0f, regen %.1f/s)"), *GetName(), Data->MaxStamina, Data->StaminaRegenRate);
}

// ---------------------------------------------------------------- estado

void ABushidoFighter::SetOpponent(ABushidoFighter* NewOpponent)
{
	Opponent = NewOpponent;
}

bool ABushidoFighter::IsGuarding() const
{
	return AbilitySystem && (AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_High) || AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_Low));
}

bool ABushidoFighter::IsDowned() const
{
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Ground_Downed);
}

bool ABushidoFighter::IsKnockedOut() const
{
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_KnockedOut);
}

void ABushidoFighter::SetLooseTag(const FGameplayTag& Tag, bool bEnabled)
{
	if (!AbilitySystem)
	{
		return;
	}
	if (bEnabled)
	{
		if (!AbilitySystem->HasMatchingGameplayTag(Tag))
		{
			AbilitySystem->AddLooseGameplayTag(Tag);
		}
	}
	else
	{
		AbilitySystem->SetLooseGameplayTagCount(Tag, 0);
	}
}

void ABushidoFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Encarar o oponente o tempo todo (por frame para a rotacao ser suave). Caido, nao gira.
	if (const ABushidoFighter* Opp = Opponent.Get(); Opp && !IsDowned())
	{
		FVector ToOpponent = Opp->GetActorLocation() - GetActorLocation();
		ToOpponent.Z = 0.f;
		if (!ToOpponent.IsNearlyZero())
		{
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), ToOpponent.Rotation(), DeltaSeconds, FaceOpponentInterpSpeed));
		}
	}
}

void ABushidoFighter::TickStaminaRegen()
{
	if (!AbilitySystem || !Vitals)
	{
		return;
	}
	const UBushidoFighterData* Data = GetDataOrDefault();
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	if (Now - LastStaminaSpendTime >= Data->StaminaRegenDelay && Vitals->GetStamina() < Vitals->GetMaxStamina())
	{
		const float Rate = Vitals->GetStaminaRegenRate() * (IsGuarding() ? Data->GuardRegenMultiplier : 1.f);
		const float NewValue = UBushidoVitalsAttributeSet::ComputeStaminaRegen(Vitals->GetStamina(), Vitals->GetMaxStamina(), Rate, StaminaRegenStep);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), NewValue);
	}

#if !UE_BUILD_SHIPPING
	if (GEngine && IsLocallyControlled())
	{
		FString State = IsKnockedOut() ? TEXT(" [NOCAUTE]") : IsDowned() ? TEXT(" [CAIDO]")
			: AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_High) ? TEXT(" [GUARDA ALTA]")
			: AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_Low) ? TEXT(" [GUARDA BAIXA]") : TEXT("");
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), StaminaRegenStep * 2.f, FColor::Cyan,
			FString::Printf(TEXT("VOCE  Consciencia %.0f  Stamina %.0f / %.0f%s"), Vitals->GetHealth(), Vitals->GetStamina(), Vitals->GetMaxStamina(), *State));
		if (const ABushidoFighter* Opp = Opponent.Get(); Opp && Opp->GetVitals())
		{
			const UBushidoVitalsAttributeSet* OV = Opp->GetVitals();
			GEngine->AddOnScreenDebugMessage(static_cast<uint64>(Opp->GetUniqueID()), StaminaRegenStep * 2.f, FColor::Orange,
				FString::Printf(TEXT("OPONENTE  Consciencia %.0f  Stamina %.0f  (cabeca %.0f / corpo %.0f / perna %.0f)%s"), OV->GetHealth(), OV->GetStamina(),
					OV->GetHeadDamage(), OV->GetBodyDamage(), OV->GetLegDamage(), Opp->IsKnockedOut() ? TEXT(" [NOCAUTE]") : Opp->IsDowned() ? TEXT(" [CAIDO]") : TEXT("")));
		}
	}
#endif
}

void ABushidoFighter::OnStaminaChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue - KINDA_SMALL_NUMBER)
	{
		LastStaminaSpendTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		UE_LOG(LogBushido, Verbose, TEXT("%s: stamina %.1f -> %.1f"), *GetName(), Data.OldValue, Data.NewValue);
	}

	const bool bExhausted = Data.NewValue <= KINDA_SMALL_NUMBER;
	const bool bHasTag = AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Exhausted);
	if (bExhausted && !bHasTag)
	{
		SetLooseTag(BushidoTags::State_Exhausted, true);
		UE_LOG(LogBushido, Log, TEXT("%s: sem gas"), *GetName());
	}
	else if (!bExhausted && bHasTag && Vitals && Data.NewValue >= Vitals->GetMaxStamina() * 0.25f)
	{
		SetLooseTag(BushidoTags::State_Exhausted, false);
	}
}

void ABushidoFighter::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue > KINDA_SMALL_NUMBER || Data.OldValue <= KINDA_SMALL_NUMBER || IsKnockedOut())
	{
		return;
	}
	if (IsDowned())
	{
		SetLooseTag(BushidoTags::State_KnockedOut, true);
		AbilitySystem->CancelAllAbilities();
		GetCharacterMovement()->DisableMovement();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(GetUpTimer);
		}
		UE_LOG(LogBushido, Log, TEXT("%s: NOCAUTE"), *GetName());
		OnKnockedOut.Broadcast(this);
	}
	else
	{
		EnterDowned();
	}
}

void ABushidoFighter::EnterDowned()
{
	if (IsDowned() || IsKnockedOut() || !AbilitySystem)
	{
		return;
	}
	const UBushidoFighterData* Data = GetDataOrDefault();
	AbilitySystem->CancelAllAbilities();
	SetLooseTag(BushidoTags::State_Guard_High, false);
	SetLooseTag(BushidoTags::State_Guard_Low, false);
	SetLooseTag(BushidoTags::State_Standing, false);
	SetLooseTag(BushidoTags::State_Ground_Downed, true);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Vitals->GetMaxHealth() * Data->DownedHealthFraction);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	PlayReaction(Data->KnockdownMontage);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(GetUpTimer, this, &ABushidoFighter::GetUp, FMath::Max(Data->DownedDuration, 0.1f), false);
	}
	UE_LOG(LogBushido, Log, TEXT("%s: KNOCKDOWN (reserva %.0f)"), *GetName(), Vitals->GetHealth());
}

void ABushidoFighter::GetUp()
{
	if (!IsDowned() || IsKnockedOut())
	{
		return;
	}
	const UBushidoFighterData* Data = GetDataOrDefault();
	SetLooseTag(BushidoTags::State_Ground_Downed, false);
	SetLooseTag(BushidoTags::State_Standing, true);
	const float Recovered = FMath::Max(Vitals->GetHealth(), Vitals->GetMaxHealth() * Data->GetUpHealthFraction);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Recovered);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	StopAnimMontage();
	PlayReaction(Data->GetUpMontage);
	UE_LOG(LogBushido, Log, TEXT("%s: levantou (consciencia %.0f)"), *GetName(), Recovered);
}

void ABushidoFighter::PlayReaction(const TSoftObjectPtr<UAnimMontage>& Montage, float PlayRate)
{
	if (UAnimMontage* Loaded = Montage.LoadSynchronous())
	{
		if (GetMesh() && GetMesh()->GetAnimInstance())
		{
			PlayAnimMontage(Loaded, PlayRate);
		}
	}
}

// ---------------------------------------------------------------- combate

FVector ABushidoFighter::GetStrikePoint(const FBushidoStrikeSpec& Spec) const
{
	const USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && MeshComp->GetSkeletalMeshAsset() && MeshComp->DoesSocketExist(Spec.HitBone))
	{
		return MeshComp->GetSocketLocation(Spec.HitBone);
	}
	return GetActorLocation() + GetActorForwardVector() * Spec.Reach + FVector(0.f, 0.f, Spec.FallbackHeight);
}

FBushidoHitOutcome ABushidoFighter::ReceiveHit(ABushidoFighter* Attacker, const FBushidoStrikeSpec& Spec)
{
	FBushidoHitOutcome Outcome;
	if (!AbilitySystem || IsKnockedOut())
	{
		return Outcome;
	}

	FGameplayTagContainer OwnedTags;
	AbilitySystem->GetOwnedGameplayTags(OwnedTags);
	Outcome = FBushidoCombatRules::ResolveHit(Spec, OwnedTags);

	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddInstigator(Attacker, Attacker);

	if (Outcome.DefenderStaminaDrain > 0.f)
	{
		FGameplayEffectSpecHandle Drain = AbilitySystem->MakeOutgoingSpec(UBushidoStaminaCostEffect::StaticClass(), 1.f, Context);
		Drain.Data->SetSetByCallerMagnitude(BushidoTags::SetByCaller_Stamina, -Outcome.DefenderStaminaDrain);
		AbilitySystem->ApplyGameplayEffectSpecToSelf(*Drain.Data.Get());
	}
	if (Outcome.Damage > 0.f)
	{
		FGameplayEffectSpecHandle Damage = AbilitySystem->MakeOutgoingSpec(UBushidoDamageEffect::StaticClass(), 1.f, Context);
		Damage.Data->SetSetByCallerMagnitude(BushidoTags::SetByCaller_Damage, Outcome.Damage);
		if (Spec.Region.IsValid())
		{
			Damage.Data->AddDynamicAssetTag(Spec.Region);
		}
		AbilitySystem->ApplyGameplayEffectSpecToSelf(*Damage.Data.Get());
	}

	UE_LOG(LogBushido, Log, TEXT("%s recebeu golpe de %s: dano %.1f%s (consciencia %.0f)"), *GetName(), *GetNameSafe(Attacker),
		Outcome.Damage, Outcome.bBlocked ? TEXT(" [BLOQUEADO]") : TEXT(""), Vitals->GetHealth());

	if (!Outcome.bBlocked && !IsDowned() && !IsKnockedOut())
	{
		PlayReaction(GetDataOrDefault()->HitReactMontage);
	}
	return Outcome;
}

bool ABushidoFighter::TryStrike(EBushidoStrikeType Type)
{
	return AbilitySystem && AbilitySystem->TryActivateAbilitiesByTag(FGameplayTagContainer(GetStrikeTag(Type)));
}

void ABushidoFighter::RefreshMoveSpeed()
{
	const UBushidoFighterData* Data = GetDataOrDefault();
	GetCharacterMovement()->MaxWalkSpeed = Data->WalkSpeed * (IsGuarding() ? Data->GuardWalkSpeedMultiplier : 1.f);
}

void ABushidoFighter::SetGuardTag(const FGameplayTag& Tag, bool bEnabled)
{
	if (IsDowned() && bEnabled)
	{
		return;
	}
	SetLooseTag(Tag, bEnabled);
	RefreshMoveSpeed();
}

// ---------------------------------------------------------------- Input

void ABushidoFighter::BuildDefaultInputIfNeeded()
{
	if (InputMapping && MoveAction && GuardHighAction && GuardLowAction && StrikeActions.Num() > 0)
	{
		return;
	}

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move_Runtime"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	GuardHighAction = NewObject<UInputAction>(this, TEXT("IA_GuardHigh_Runtime"));
	GuardLowAction = NewObject<UInputAction>(this, TEXT("IA_GuardLow_Runtime"));
	InputMapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Fighter_Runtime"));

	auto Swizzle = [this]() { UInputModifierSwizzleAxis* M = NewObject<UInputModifierSwizzleAxis>(InputMapping); M->Order = EInputAxisSwizzle::YXZ; return M; };
	auto Negate = [this]() { return NewObject<UInputModifierNegate>(InputMapping); };

	InputMapping->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& S = InputMapping->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(Swizzle());
		S.Modifiers.Add(Negate());
	}
	InputMapping->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate());
	InputMapping->MapKey(MoveAction, EKeys::D);
	InputMapping->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	InputMapping->MapKey(GuardHighAction, EKeys::LeftShift);
	InputMapping->MapKey(GuardHighAction, EKeys::Gamepad_LeftShoulder);
	InputMapping->MapKey(GuardLowAction, EKeys::LeftControl);
	InputMapping->MapKey(GuardLowAction, EKeys::Gamepad_LeftTrigger);

	// Golpes. A tecla F e o botao A fazem o golpe de chao: tiro de meta em pe, pedalada quando caido.
	struct FKeyBind { EBushidoStrikeType Type; FKey Keyboard; FKey Pad; FKey Extra; };
	const FKeyBind Binds[] = {
		{ EBushidoStrikeType::Jab,        EKeys::J, EKeys::Gamepad_FaceButton_Left,  EKeys::LeftMouseButton },
		{ EBushidoStrikeType::Cross,      EKeys::K, EKeys::Gamepad_FaceButton_Top,   EKeys::RightMouseButton },
		{ EBushidoStrikeType::BodyKick,   EKeys::L, EKeys::Gamepad_FaceButton_Right, EKeys::Invalid },
		{ EBushidoStrikeType::LegKick,    EKeys::Q, EKeys::Gamepad_RightShoulder,    EKeys::Invalid },
		{ EBushidoStrikeType::Knee,       EKeys::E, EKeys::Gamepad_RightTrigger,     EKeys::Invalid },
		{ EBushidoStrikeType::SoccerKick, EKeys::F, EKeys::Gamepad_FaceButton_Bottom, EKeys::Invalid },
		{ EBushidoStrikeType::Stomp,      EKeys::V, EKeys::Gamepad_RightThumbstick,  EKeys::Invalid },
	};
	for (const FKeyBind& Bind : Binds)
	{
		UInputAction* Action = NewObject<UInputAction>(this, *FString::Printf(TEXT("IA_Strike_%s_Runtime"), *UEnum::GetValueAsString(Bind.Type).RightChop(20)));
		StrikeActions.Add(Bind.Type, Action);
		InputMapping->MapKey(Action, Bind.Keyboard);
		InputMapping->MapKey(Action, Bind.Pad);
		if (Bind.Extra.IsValid())
		{
			InputMapping->MapKey(Action, Bind.Extra);
		}
	}
}

void ABushidoFighter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildDefaultInputIfNeeded();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InputMapping, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogBushido, Error, TEXT("%s: o projeto precisa usar UEnhancedInputComponent"), *GetName());
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABushidoFighter::Input_Move);
	Input->BindAction(GuardHighAction, ETriggerEvent::Started, this, &ABushidoFighter::Input_GuardHighStarted);
	Input->BindAction(GuardHighAction, ETriggerEvent::Completed, this, &ABushidoFighter::Input_GuardHighCompleted);
	Input->BindAction(GuardLowAction, ETriggerEvent::Started, this, &ABushidoFighter::Input_GuardLowStarted);
	Input->BindAction(GuardLowAction, ETriggerEvent::Completed, this, &ABushidoFighter::Input_GuardLowCompleted);
	for (const TPair<EBushidoStrikeType, TObjectPtr<UInputAction>>& Pair : StrikeActions)
	{
		Input->BindAction(Pair.Value.Get(), ETriggerEvent::Started, this, &ABushidoFighter::Input_Strike, Pair.Key);
	}
}

void ABushidoFighter::Input_Move(const FInputActionValue& Value)
{
	if (IsDowned())
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void ABushidoFighter::Input_GuardHighStarted() { SetGuardTag(BushidoTags::State_Guard_High, true); }
void ABushidoFighter::Input_GuardHighCompleted() { SetGuardTag(BushidoTags::State_Guard_High, false); }
void ABushidoFighter::Input_GuardLowStarted() { SetGuardTag(BushidoTags::State_Guard_Low, true); }
void ABushidoFighter::Input_GuardLowCompleted() { SetGuardTag(BushidoTags::State_Guard_Low, false); }

void ABushidoFighter::Input_Strike(EBushidoStrikeType Type)
{
	if (Type == EBushidoStrikeType::SoccerKick && IsDowned())
	{
		Type = EBushidoStrikeType::Upkick;
	}
	TryStrike(Type);
}
