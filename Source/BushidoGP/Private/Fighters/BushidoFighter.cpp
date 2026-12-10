#include "Fighters/BushidoFighter.h"

#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Combat/BushidoGA_Strike.h"
#include "Components/CapsuleComponent.h"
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
	if (UClass* Anim = Data->AnimClass.LoadSynchronous())
	{
		MeshComp->SetAnimInstanceClass(Anim);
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

	if (HasAuthority())
	{
		TArray<TSubclassOf<UBushidoGameplayAbility>> Abilities = Data->DefaultAbilities;
		if (Abilities.Num() == 0)
		{
			Abilities.Add(UBushidoGA_Strike::StaticClass());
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

	AbilitySystem->AddLooseGameplayTag(BushidoTags::State_Standing);
	RefreshMoveSpeed();
	UE_LOG(LogBushido, Log, TEXT("%s: GAS iniciado (stamina %.0f, regen %.1f/s)"), *GetName(), Data->MaxStamina, Data->StaminaRegenRate);
}

void ABushidoFighter::SetOpponent(ABushidoFighter* NewOpponent)
{
	Opponent = NewOpponent;
}

bool ABushidoFighter::IsGuarding() const
{
	return AbilitySystem && (AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_High) || AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_Low));
}

void ABushidoFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Encarar o oponente o tempo todo (precisa ser por frame para a rotacao ser suave).
	if (const ABushidoFighter* Opp = Opponent.Get())
	{
		FVector ToOpponent = Opp->GetActorLocation() - GetActorLocation();
		ToOpponent.Z = 0.f;
		if (!ToOpponent.IsNearlyZero())
		{
			const FRotator Target = ToOpponent.Rotation();
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Target, DeltaSeconds, FaceOpponentInterpSpeed));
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
		const FString Guard = AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_High) ? TEXT(" [GUARDA ALTA]")
			: AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Guard_Low) ? TEXT(" [GUARDA BAIXA]") : TEXT("");
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), StaminaRegenStep * 2.f, FColor::Cyan,
			FString::Printf(TEXT("%s  Stamina %.0f / %.0f%s"), *GetName(), Vitals->GetStamina(), Vitals->GetMaxStamina(), *Guard));
	}
#endif
}

void ABushidoFighter::OnStaminaChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue - KINDA_SMALL_NUMBER)
	{
		LastStaminaSpendTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		UE_LOG(LogBushido, Log, TEXT("%s: stamina %.1f -> %.1f"), *GetName(), Data.OldValue, Data.NewValue);
	}

	const bool bExhausted = Data.NewValue <= KINDA_SMALL_NUMBER;
	const bool bHasTag = AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_Exhausted);
	if (bExhausted && !bHasTag)
	{
		AbilitySystem->AddLooseGameplayTag(BushidoTags::State_Exhausted);
		UE_LOG(LogBushido, Log, TEXT("%s: sem gas"), *GetName());
	}
	else if (!bExhausted && bHasTag && Vitals && Data.NewValue >= Vitals->GetMaxStamina() * 0.25f)
	{
		AbilitySystem->RemoveLooseGameplayTag(BushidoTags::State_Exhausted);
	}
}

void ABushidoFighter::RefreshMoveSpeed()
{
	const UBushidoFighterData* Data = GetDataOrDefault();
	GetCharacterMovement()->MaxWalkSpeed = Data->WalkSpeed * (IsGuarding() ? Data->GuardWalkSpeedMultiplier : 1.f);
}

void ABushidoFighter::SetGuardTag(const FGameplayTag& Tag, bool bEnabled)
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
		AbilitySystem->RemoveLooseGameplayTag(Tag);
	}
	RefreshMoveSpeed();
}

// ---------------------------------------------------------------- Input

void ABushidoFighter::BuildDefaultInputIfNeeded()
{
	if (InputMapping && MoveAction && GuardHighAction && GuardLowAction && StrikeAction)
	{
		return;
	}

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move_Runtime"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	GuardHighAction = NewObject<UInputAction>(this, TEXT("IA_GuardHigh_Runtime"));
	GuardLowAction = NewObject<UInputAction>(this, TEXT("IA_GuardLow_Runtime"));
	StrikeAction = NewObject<UInputAction>(this, TEXT("IA_Strike_Runtime"));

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
	InputMapping->MapKey(StrikeAction, EKeys::LeftMouseButton);
	InputMapping->MapKey(StrikeAction, EKeys::J);
	InputMapping->MapKey(StrikeAction, EKeys::Gamepad_FaceButton_Left);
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
	Input->BindAction(StrikeAction, ETriggerEvent::Started, this, &ABushidoFighter::Input_Strike);
}

void ABushidoFighter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void ABushidoFighter::Input_GuardHighStarted() { SetGuardTag(BushidoTags::State_Guard_High, true); }
void ABushidoFighter::Input_GuardHighCompleted() { SetGuardTag(BushidoTags::State_Guard_High, false); }
void ABushidoFighter::Input_GuardLowStarted() { SetGuardTag(BushidoTags::State_Guard_Low, true); }
void ABushidoFighter::Input_GuardLowCompleted() { SetGuardTag(BushidoTags::State_Guard_Low, false); }

void ABushidoFighter::Input_Strike()
{
	if (AbilitySystem)
	{
		AbilitySystem->TryActivateAbilitiesByTag(FGameplayTagContainer(BushidoTags::Ability_Strike_Punch_Jab));
	}
}
