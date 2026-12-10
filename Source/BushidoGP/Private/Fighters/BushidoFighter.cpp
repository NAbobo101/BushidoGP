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
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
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
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"

#if !UE_BUILD_SHIPPING
namespace
{
	// Demonstracao/captura: o lutador do jogador repete um golpe sozinho (indice do EBushidoStrikeType; -1 desliga).
	// Ex.: bushido.Demo.Strike 2 (chute no corpo). Usado para tirar print e conferir animacao sem controle na mao.
	TAutoConsoleVariable<int32> CVarDemoStrike(TEXT("bushido.Demo.Strike"), -1,
		TEXT("Golpe repetido pelo lutador do jogador (0 Jab, 1 Cross, 2 BodyKick, 3 LegKick, 4 Knee, 5 SoccerKick, 6 Stomp, 7 Upkick; -1 desliga)."));
	TAutoConsoleVariable<float> CVarDemoInterval(TEXT("bushido.Demo.Interval"), 2.f, TEXT("Segundos entre os golpes de demonstracao."));
	TAutoConsoleVariable<int32> CVarDemoKnockdown(TEXT("bushido.Demo.Knockdown"), 0, TEXT("1 = derruba o oponente do jogador sempre que ele estiver em pe (para ver a queda e o jogo de chao)."));
	TAutoConsoleVariable<float> CVarDemoTimeDilation(TEXT("bushido.Demo.TimeDilation"), 1.f, TEXT("Camera lenta do mundo durante a demonstracao (1 = normal)."));
}
#endif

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

	PhysicalAnimation = CreateDefaultSubobject<UPhysicalAnimationComponent>(TEXT("PhysicalAnimation"));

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
		World->GetTimerManager().ClearTimer(FallTimer);
		World->GetTimerManager().ClearTimer(GetUpBlendTimer);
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
	AbilitySystem->AbilityEndedCallbacks.AddUObject(this, &ABushidoFighter::OnAbilityEnded);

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

#if !UE_BUILD_SHIPPING
	if (CVarDemoKnockdown.GetValueOnGameThread() > 0 && IsPlayerControlled())
	{
		if (ABushidoFighter* Opp = Opponent.Get(); Opp && !Opp->IsDowned() && !Opp->IsKnockedOut())
		{
			Opp->EnterDowned();
		}
	}
	if (const int32 Demo = CVarDemoStrike.GetValueOnGameThread(); Demo >= 0 && Demo <= static_cast<int32>(EBushidoStrikeType::Upkick) && IsPlayerControlled())
	{
		UWorld* World = GetWorld();
		World->GetWorldSettings()->SetTimeDilation(FMath::Clamp(CVarDemoTimeDilation.GetValueOnGameThread(), 0.05f, 1.f));
		if (World->GetTimeSeconds() - LastDemoStrikeTime >= CVarDemoInterval.GetValueOnGameThread() && !IsStriking())
		{
			LastDemoStrikeTime = World->GetTimeSeconds();
			TryStrike(static_cast<EBushidoStrikeType>(Demo));
		}
	}
#endif

	// Encarar o oponente o tempo todo (por frame para a rotacao ser suave). Caido, nao gira.
	if (const ABushidoFighter* Opp = Opponent.Get(); Opp && !IsDowned())
	{
		FVector ToOpponent = Opp->GetBodyLocation() - GetActorLocation();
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
	EnterDownedWithProfile(GetDamageProfile());
}

FBushidoDamageProfile ABushidoFighter::GetDamageProfile() const
{
	FBushidoDamageProfile Profile;
	if (Vitals)
	{
		Profile.Head = Vitals->GetHeadDamage();
		Profile.Body = Vitals->GetBodyDamage();
	}
	Profile.LegLeft = LegDamageLeft;
	Profile.LegRight = LegDamageRight;
	Profile.LastHitPush = LastHitPush;
	return Profile;
}

void ABushidoFighter::EnterDownedWithProfile(const FBushidoDamageProfile& Profile)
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
	// Caido nao barra o outro lutador: quem esta em pe pode chegar por cima para o pisao/tiro de meta.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	// Plano deterministico (regra) + corpo de referencia; a fisica so desenha (ADR 0003).
	FallPlan = FBushidoFallRules::Plan(Profile);
	FallDirection = (GetActorForwardVector() * FallPlan.LocalDirection.X + GetActorRightVector() * FallPlan.LocalDirection.Y).GetSafeNormal2D();
	FallFeet = GetActorLocation();
	FallCanvasZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (!(Data->Fall.bPhysicsFall && StartPhysicsFall()))
	{
		PlayReaction(Data->KnockdownMontage, 1.f, Data->KnockdownStartTime);
	}
	UE_LOG(LogBushido, Log, TEXT("%s: queda %s para (%.2f, %.2f) [cabeca %.0f corpo %.0f perna E %.0f D %.0f]%s"), *GetName(),
		*UEnum::GetValueAsString(FallPlan.Kind), FallPlan.LocalDirection.X, FallPlan.LocalDirection.Y,
		Profile.Head, Profile.Body, Profile.LegLeft, Profile.LegRight, bRagdoll ? TEXT(" (fisica)") : TEXT(""));
	PlayRumble(1.f, 0.6f);
	InputBuffer.Clear();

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
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	StopAnimMontage();

	// Levanta de onde o corpo esta: corpo de referencia (regra) e, com fisica, a pose real decide a variacao.
	EBushidoBodyOrientation Orientation = EBushidoBodyOrientation::FaceUp;
	FVector Pelvis = GetBodyLocation();
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (bRagdoll && MeshComp)
	{
		Pelvis = MeshComp->GetSocketLocation(TEXT("pelvis"));
		Orientation = FBushidoFallRules::Orientation(Pelvis, MeshComp->GetSocketLocation(TEXT("head")),
			MeshComp->GetSocketLocation(TEXT("thigh_l")), MeshComp->GetSocketLocation(TEXT("thigh_r")));
	}
	SetActorLocation(FVector(Pelvis.X, Pelvis.Y, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);

	const float Groggy = Vitals->GetMaxHealth() > 0.f ? Vitals->GetHeadDamage() / Vitals->GetMaxHealth() : 0.f;
	const int32 Variant = FBushidoFallRules::ChooseGetUp(Data->GetUpVariants, Orientation);
	if (Data->GetUpVariants.IsValidIndex(Variant))
	{
		const FBushidoGetUpVariant& V = Data->GetUpVariants[Variant];
		PlayReaction(V.Montage, FBushidoFallRules::GetUpPlayRate(V.PlayRate, Groggy), V.StartTime);
	}
	else
	{
		PlayReaction(Data->GetUpMontage, FBushidoFallRules::GetUpPlayRate(1.f, Groggy));
	}

	if (bRagdoll && GetWorld())
	{
		// Fisica -> animacao por peso, para nao "teleportar" a pose.
		GetWorld()->GetTimerManager().ClearTimer(FallTimer);
		GetUpBlendElapsed = 0.f;
		GetWorld()->GetTimerManager().SetTimer(GetUpBlendTimer, this, &ABushidoFighter::TickGetUpBlend, FallStep, true);
	}
	UE_LOG(LogBushido, Log, TEXT("%s: levantou (consciencia %.0f, %s, variacao %d)"), *GetName(), Recovered,
		Orientation == EBushidoBodyOrientation::FaceUp ? TEXT("de costas") : TEXT("de brucos"), Variant);
}

void ABushidoFighter::PlayReaction(const TSoftObjectPtr<UAnimMontage>& Montage, float PlayRate, float StartTime)
{
	if (UAnimMontage* Loaded = Montage.LoadSynchronous())
	{
		if (UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			Anim->Montage_Play(Loaded, PlayRate, EMontagePlayReturnType::MontageLength, FMath::Clamp(StartTime, 0.f, Loaded->GetPlayLength()));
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

FVector ABushidoFighter::GetBodyLocation() const
{
	if (IsDowned())
	{
		FVector Feet, Head;
		GetDownedBody(Feet, Head);
		return FMath::Lerp(Feet, Head, GetDataOrDefault()->Fall.PelvisFraction);
	}
	return GetActorLocation();
}

void ABushidoFighter::GetDownedBody(FVector& OutFeet, FVector& OutHead) const
{
	FBushidoFallRules::BodySegment(FallFeet, FallCanvasZ, FallDirection, GetDataOrDefault()->Fall, OutFeet, OutHead);
}

float ABushidoFighter::GetHurtGap(const FVector& Point, float Radius) const
{
	if (IsDowned())
	{
		FVector Feet, Head;
		GetDownedBody(Feet, Head);
		return FBushidoFallRules::SphereSegmentGap(Point, Radius, Feet, Head, GetDataOrDefault()->Fall.BodyRadius);
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	return FBushidoCombatRules::SphereCapsuleGap(Point, Radius, GetActorLocation(), Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight());
}

// ---------------------------------------------------------------- queda por fisica (so visual)

bool ABushidoFighter::StartPhysicsFall()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !MeshComp->GetPhysicsAsset() || !PhysicalAnimation || !GetWorld())
	{
		return false;
	}
	StopAnimMontage();
	MeshCollisionProfile = MeshComp->GetCollisionProfileName();
	MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	PhysicalAnimation->SetSkeletalMeshComponent(MeshComp);
	MeshComp->SetAllBodiesBelowSimulatePhysics(TEXT("pelvis"), true, true);
	MeshComp->SetAllBodiesBelowPhysicsBlendWeight(TEXT("pelvis"), 1.f, false, true);
	bRagdoll = true;
	FallElapsed = 0.f;
	ApplyMuscles(0.f);
	MeshComp->AddImpulseToAllBodiesBelow(FallDirection * GetDataOrDefault()->Fall.FallSpeed, TEXT("pelvis"), true, true);
	GetWorld()->GetTimerManager().SetTimer(FallTimer, this, &ABushidoFighter::TickPhysicsFall, FallStep, true);
	return true;
}

void ABushidoFighter::ApplyMuscles(float Elapsed)
{
	const FBushidoFallSettings& Fall = GetDataOrDefault()->Fall;
	// Coluna primeiro (inclui bracos e cabeca), depois sobrescreve bracos, cabeca e cada perna.
	struct FGroupBone { const TCHAR* Bone; EBushidoLimbGroup Group; };
	static const FGroupBone Groups[] = {
		{ TEXT("spine_01"), EBushidoLimbGroup::Spine }, { TEXT("clavicle_l"), EBushidoLimbGroup::Arms }, { TEXT("clavicle_r"), EBushidoLimbGroup::Arms },
		{ TEXT("neck_01"), EBushidoLimbGroup::Head }, { TEXT("thigh_l"), EBushidoLimbGroup::LegLeft }, { TEXT("thigh_r"), EBushidoLimbGroup::LegRight },
	};
	for (const FGroupBone& G : Groups)
	{
		const float S = FBushidoFallRules::LimbStrength(FallPlan.Kind, G.Group, Elapsed, Fall.MuscleFadeTime);
		FPhysicalAnimationData Muscle;
		Muscle.bIsLocalSimulation = true;
		Muscle.OrientationStrength = Fall.MuscleStrength * S;
		Muscle.AngularVelocityStrength = Fall.MuscleStrength * 0.1f * S;
		Muscle.PositionStrength = 0.f;
		Muscle.VelocityStrength = 0.f;
		PhysicalAnimation->ApplyPhysicalAnimationSettingsBelow(G.Bone, Muscle, true);
	}
}

void ABushidoFighter::TickPhysicsFall()
{
	FallElapsed += FallStep;
	ApplyMuscles(FallElapsed);
	if (FallElapsed > GetDataOrDefault()->Fall.MuscleFadeTime * 1.6f && GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(FallTimer); // tudo mole: so a gravidade agora
	}
}

void ABushidoFighter::TickGetUpBlend()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	const float BlendTime = FMath::Max(GetDataOrDefault()->Fall.GetUpBlendTime, FallStep);
	GetUpBlendElapsed += FallStep;
	const float Weight = 1.f - FMath::Clamp(GetUpBlendElapsed / BlendTime, 0.f, 1.f);
	if (MeshComp)
	{
		MeshComp->SetAllBodiesBelowPhysicsBlendWeight(TEXT("pelvis"), Weight, false, true);
	}
	if (Weight <= 0.f)
	{
		EndPhysics();
	}
}

void ABushidoFighter::EndPhysics()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FallTimer);
		World->GetTimerManager().ClearTimer(GetUpBlendTimer);
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (bRagdoll && MeshComp)
	{
		MeshComp->SetAllBodiesBelowSimulatePhysics(TEXT("pelvis"), false, true);
		MeshComp->SetAllBodiesBelowPhysicsBlendWeight(TEXT("pelvis"), 0.f, false, true);
		if (!MeshCollisionProfile.IsNone())
		{
			MeshComp->SetCollisionProfileName(MeshCollisionProfile);
		}
		const UBushidoFighterData* Data = GetDataOrDefault();
		MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		MeshComp->SetRelativeLocationAndRotation(Data->MeshOffset, Data->MeshRotation);
	}
	bRagdoll = false;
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

	// Memoria do corpo para a queda (ADR 0003): lado da perna atingida e para onde o golpe empurra.
	if (Attacker)
	{
		if (Outcome.Damage > 0.f && Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Leg))
		{
			const float Side = FVector::DotProduct(Attacker->GetStrikePoint(Spec) - GetActorLocation(), GetActorRightVector());
			(Side >= 0.f ? LegDamageRight : LegDamageLeft) += Outcome.Damage;
		}
		const FVector Push = (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
		if (!Push.IsNearlyZero())
		{
			LastHitPush = FVector2D(FVector::DotProduct(Push, GetActorForwardVector()), FVector::DotProduct(Push, GetActorRightVector()));
		}
	}

	UE_LOG(LogBushido, Log, TEXT("%s recebeu golpe de %s: dano %.1f%s (consciencia %.0f)"), *GetName(), *GetNameSafe(Attacker),
		Outcome.Damage, Outcome.bBlocked ? TEXT(" [BLOQUEADO]") : TEXT(""), Vitals->GetHealth());

	if (!Outcome.bBlocked && !IsDowned() && !IsKnockedOut())
	{
		PlayReaction(GetDataOrDefault()->HitReactMontage);
	}

	// Quem apanha sente mais que quem acerta.
	const float Rumble = FBushidoInputRules::HitRumbleIntensity(Outcome.Damage + Outcome.DefenderStaminaDrain, Outcome.bBlocked);
	PlayRumble(Rumble, 0.18f);
	if (Attacker)
	{
		Attacker->PlayRumble(Rumble * 0.5f, 0.1f);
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
	const FBushidoDefaultInput Default = FBushidoDefaultInput::Build(this, StickDeadZone);
	InputMapping = Default.Mapping;
	MoveAction = Default.Move;
	GuardHighAction = Default.GuardHigh;
	GuardLowAction = Default.GuardLow;
	StrikeActions.Reset();
	for (const TPair<EBushidoStrikeType, UInputAction*>& Pair : Default.Strikes)
	{
		StrikeActions.Add(Pair.Key, Pair.Value);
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
	HandleStrikeInput(Type);
}

bool ABushidoFighter::IsStriking() const
{
	if (!AbilitySystem)
	{
		return false;
	}
	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		if (Spec.IsActive())
		{
			return true;
		}
	}
	return false;
}

bool ABushidoFighter::HandleStrikeInput(EBushidoStrikeType Type)
{
	if (!AbilitySystem || IsKnockedOut())
	{
		return false;
	}
	const ABushidoFighter* Opp = Opponent.Get();
	const EBushidoStrikeType Resolved = FBushidoInputRules::ResolveContextualStrike(Type, IsDowned(), Opp && Opp->IsDowned());

	if (IsStriking())
	{
		// Ocupado: guarda o botao original (o contexto e resolvido de novo quando sair).
		InputBuffer.Push(Type, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
		return false;
	}
	InputBuffer.Clear();
	// Sem cair para o golpe do botao: chute em pe contra oponente caido nao acerta e so gastaria stamina.
	return TryStrike(Resolved);
}

void ABushidoFighter::OnAbilityEnded(UGameplayAbility* /*Ability*/)
{
	if (InputBuffer.HasPending())
	{
		// Fora do EndAbility: ativar outra ability dentro do callback de fim e reentrante.
		GetWorldTimerManager().SetTimerForNextTick(this, &ABushidoFighter::FlushInputBuffer);
	}
}

void ABushidoFighter::FlushInputBuffer()
{
	if (IsStriking() || !GetWorld())
	{
		return;
	}
	EBushidoStrikeType Type;
	if (InputBuffer.Consume(GetWorld()->GetTimeSeconds(), GetDataOrDefault()->InputBufferWindow, Type))
	{
		UE_LOG(LogBushido, Verbose, TEXT("%s: golpe do buffer %s"), *GetName(), *UEnum::GetValueAsString(Type));
		HandleStrikeInput(Type);
	}
}

void ABushidoFighter::PlayRumble(float Intensity, float Duration) const
{
	if (!bForceFeedback || Intensity <= 0.f)
	{
		return;
	}
	if (APlayerController* PC = Cast<APlayerController>(GetController()); PC && PC->IsLocalController())
	{
		PC->PlayDynamicForceFeedback(Intensity, Duration, true, true, true, true);
	}
}
