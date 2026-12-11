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
#include "Match/BushidoGameMode.h"
#include "Match/BushidoFightScenario.h"
#include "UObject/StrongObjectPtr.h"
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
	TAutoConsoleVariable<int32> CVarDebugText(TEXT("bushido.Debug.Text"), 0, TEXT("1 = texto de debug dos vitais na tela (o HUD ja mostra o essencial)."));
	TAutoConsoleVariable<float> CVarDemoInterval(TEXT("bushido.Demo.Interval"), 2.f, TEXT("Segundos entre os golpes de demonstracao."));
	TAutoConsoleVariable<int32> CVarDemoKnockdown(TEXT("bushido.Demo.Knockdown"), 0, TEXT("1 = derruba o oponente do jogador quando ele estiver firme de novo (ver queda e levantar)."));
	TAutoConsoleVariable<int32> CVarDemoFallProfile(TEXT("bushido.Demo.FallProfile"), -1,
		TEXT("Perfil de dano da queda de demonstracao: -1 dano real, 0 cabeca, 1 barriga, 2 perna esquerda, 3 perna direita, 4 cabeca grogue (levanta devagar), 5 alterna 0..4."));
	TAutoConsoleVariable<float> CVarDemoKnockdownPause(TEXT("bushido.Demo.KnockdownPause"), 1.5f, TEXT("Segundos firme antes da proxima queda de demonstracao."));
	TAutoConsoleVariable<FString> CVarScenario(TEXT("bushido.Scenario"), TEXT(""),
		TEXT("Roda um cenario de luta (/Game/Bushido/Scenarios/<nome>) no PIE: posiciona, aplica o estado, executa a linha do tempo e loga as verificacoes."));
	TAutoConsoleVariable<int32> CVarScenarioLoop(TEXT("bushido.Scenario.Loop"), 1, TEXT("1 = repete o cenario ao terminar."));
	TAutoConsoleVariable<int32> CVarDemoCameraSide(TEXT("bushido.Demo.CameraSide"), 0, TEXT("1 = camera de lado, aberta, para ver os dois lutadores."));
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
	// Camera de luta nao colide com o ringue (postes/tablado empurravam a camera para dentro da geometria).
	CameraBoom->bDoCollisionTest = false;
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
		World->GetTimerManager().ClearTimer(FlinchTimer);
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
	ApplyDazeSway();
	TickRopes();

#if !UE_BUILD_SHIPPING
	if (IsPlayerControlled())
	{
		TickScenario();
	}
	if (CVarDemoCameraSide.GetValueOnGameThread() > 0 && IsPlayerControlled() && CameraBoom)
	{
		CameraBoom->SetRelativeRotation(FRotator(-8.f, 90.f, 0.f));
		CameraBoom->TargetArmLength = 520.f;
		CameraBoom->SocketOffset = FVector(0.f, -150.f, 40.f);
	}
	if (CVarDemoKnockdown.GetValueOnGameThread() > 0 && IsPlayerControlled())
	{
		ABushidoFighter* Opp = Opponent.Get();
		const double Now = GetWorld()->GetTimeSeconds();
		const bool bFirm = Opp && !Opp->IsDowned() && !Opp->IsKnockedOut() && Opp->GetGetUpPhase() == EBushidoGetUpPhase::None;
		if (!bFirm)
		{
			LastDemoStrikeTime = Now; // reaproveitado como "desde quando esta firme"
		}
		else if (Now - LastDemoStrikeTime >= CVarDemoKnockdownPause.GetValueOnGameThread())
		{
			const int32 Setting = CVarDemoFallProfile.GetValueOnGameThread();
			const int32 Profile = Setting == 5 ? (DemoFallCount++ % 5) : Setting;
			if (Profile < 0)
			{
				Opp->EnterDowned();
			}
			else
			{
				FBushidoDamageProfile P;
				P.Head = (Profile == 0) ? 40.f : (Profile == 4 ? 90.f : 0.f);
				P.Body = Profile == 1 ? 40.f : 0.f;
				P.LegLeft = Profile == 2 ? 40.f : 0.f;
				P.LegRight = Profile == 3 ? 40.f : 0.f;
				if (Profile == 4)
				{
					Opp->GetAbilitySystemComponent()->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHeadDamageAttribute(), 90.f);
				}
				Opp->SetLegDamage(P.LegLeft, P.LegRight);
				UE_LOG(LogBushido, Log, TEXT("DEMO: queda com perfil %d"), Profile);
				Opp->EnterDownedWithProfile(P);
			}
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
	const bool bGettingUp = GetUpPhase == EBushidoGetUpPhase::Turning || GetUpPhase == EBushidoGetUpPhase::Base || GetUpPhase == EBushidoGetUpPhase::Rising;
	if (const ABushidoFighter* Opp = Opponent.Get(); Opp && !IsDowned() && !bGettingUp)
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

	// Clareia so em pe (no chao o levantar usa o atordoamento do momento da queda).
	if (Vitals->GetDaze() > 0.f && !IsDowned() && GetUpPhase == EBushidoGetUpPhase::None)
	{
		const float NewDaze = FBushidoDazeRules::Recover(Vitals->GetDaze(), StaminaRegenStep, static_cast<float>(Now - LastHeadHitTime), Data->Chin);
		if (NewDaze != Vitals->GetDaze())
		{
			AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetDazeAttribute(), NewDaze);
			RefreshMoveSpeed();
		}
	}

	if (Now - LastStaminaSpendTime >= Data->StaminaRegenDelay && Vitals->GetStamina() < Vitals->GetMaxStamina())
	{
		const float Rate = Vitals->GetStaminaRegenRate() * (IsGuarding() ? Data->GuardRegenMultiplier : 1.f);
		const float NewValue = UBushidoVitalsAttributeSet::ComputeStaminaRegen(Vitals->GetStamina(), Vitals->GetMaxStamina(), Rate, StaminaRegenStep);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), NewValue);
	}

#if !UE_BUILD_SHIPPING
	static IConsoleVariable* DebugText = IConsoleManager::Get().FindConsoleVariable(TEXT("bushido.Debug.Text"));
	if (GEngine && IsLocallyControlled() && DebugText && DebugText->GetInt() > 0)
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
	ResetGetUp();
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
	OnDowned.Broadcast(this);
	UE_LOG(LogBushido, Log, TEXT("%s: queda %s para (%.2f, %.2f) [cabeca %.0f corpo %.0f perna E %.0f D %.0f]%s"), *GetName(),
		*UEnum::GetValueAsString(FallPlan.Kind), FallPlan.LocalDirection.X, FallPlan.LocalDirection.Y,
		Profile.Head, Profile.Body, Profile.LegLeft, Profile.LegRight, bRagdoll ? TEXT(" (fisica)") : TEXT(""));
	PlayRumble(1.f, 0.6f);
	InputBuffer.Clear();

	if (UWorld* World = GetWorld())
	{
		// Um timer de passo fixo; quando levantar e cada fase saem do tempo desde o knockdown (sem acumular atraso).
		DownedAt = World->GetTimeSeconds();
		World->GetTimerManager().SetTimer(GetUpTimer, this, &ABushidoFighter::TickDownedState, FallStep, true);
	}
	UE_LOG(LogBushido, Log, TEXT("%s: KNOCKDOWN (reserva %.0f)"), *GetName(), Vitals->GetHealth());
}

EBushidoBodyOrientation ABushidoFighter::GetDownedOrientation() const
{
	return FallPlan.LocalDirection.X > 0.3f ? EBushidoBodyOrientation::FaceDown : EBushidoBodyOrientation::FaceUp;
}

void ABushidoFighter::GetUp()
{
	if (!IsDowned() || IsKnockedOut() || GetUpPhase != EBushidoGetUpPhase::None)
	{
		return;
	}
	const UBushidoFighterData* Data = GetDataOrDefault();
	const float Recovered = FMath::Max(Vitals->GetHealth(), Vitals->GetMaxHealth() * Data->GetUpHealthFraction);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Recovered);

	// Plano deterministico do levantar a partir do estado do lutador.
	const float MaxHealth = FMath::Max(Vitals->GetMaxHealth(), 1.f);
	FBushidoGetUpInput In;
	In.Orientation = GetDownedOrientation();
	In.Groggy = Vitals->GetDaze();
	In.LegLeft = LegDamageLeft / MaxHealth;
	In.LegRight = LegDamageRight / MaxHealth;
	In.Stamina = Vitals->GetMaxStamina() > 0.f ? Vitals->GetStamina() / Vitals->GetMaxStamina() : 1.f;
	{
		const ABushidoGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABushidoGameMode>() : nullptr;
		In.DistanceToRopes = (GM ? GM : GetDefault<ABushidoGameMode>())->DistanceToRopes(GetBodyLocation());
	}
	GetUpPlan = FBushidoGetUpRules::Plan(In, Data->GetUpRules);

	// Levanta de onde o corpo de referencia esta (regra), de frente para o oponente (technical stand-up).
	StopAnimMontage();
	const FVector Pelvis = GetBodyLocation();
	FRotator Facing = GetActorRotation();
	if (const ABushidoFighter* Opp = Opponent.Get())
	{
		Facing = (Opp->GetActorLocation() - Pelvis).GetSafeNormal2D().Rotation();
	}
	SetActorLocationAndRotation(FVector(Pelvis.X, Pelvis.Y, GetActorLocation().Z), Facing, false, nullptr, ETeleportType::TeleportPhysics);
	GetUpVariantIndex = FBushidoFallRules::ChooseGetUp(Data->GetUpVariants, In.Orientation);

	// A fisica sai ao longo de toda a fase Turning, rumo a pose da base.
	if (bRagdoll && GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(FallTimer);
		GetUpBlendElapsed = 0.f;
		GetWorld()->GetTimerManager().SetTimer(GetUpBlendTimer, this, &ABushidoFighter::TickGetUpBlend, FallStep, true);
	}

	UE_LOG(LogBushido, Log, TEXT("%s: levantando (%s, %d fases, %.1f s, apoio %s%s, consciencia %.0f)"), *GetName(),
		*UEnum::GetValueAsString(GetUpPlan.Style), GetUpPlan.Steps.Num(), GetUpPlan.TotalTime(),
		GetUpPlan.SupportSide > 0 ? TEXT("direita") : TEXT("esquerda"), GetUpPlan.bStumbles ? TEXT(", tropeca") : TEXT(""), Recovered);
	if (GetUpStartAt <= 0.0 && GetWorld())
	{
		GetUpStartAt = GetWorld()->GetTimeSeconds();
	}
	EnterGetUpStep(0);
}

void ABushidoFighter::EnterGetUpStep(int32 Index)
{
	if (!GetUpPlan.Steps.IsValidIndex(Index))
	{
		ResetGetUp();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(GetUpTimer);
		}
		RefreshMoveSpeed();
		UE_LOG(LogBushido, Log, TEXT("%s: firme de novo"), *GetName());
		return;
	}
	GetUpStep = Index;
	const EBushidoGetUpPhase Previous = GetUpPhase;
	GetUpPhase = GetUpPlan.Steps[Index].Phase;
	ApplyGetUpVisual(GetUpPhase, Previous, GetUpPlan.Steps[Index].Duration);
	const bool bOnGround = FBushidoGetUpRules::CountsAsDowned(GetUpPhase);

	SetLooseTag(BushidoTags::State_Ground_Downed, bOnGround);
	SetLooseTag(BushidoTags::State_TurtlePosition, bOnGround && GetUpPlan.Style == EBushidoGetUpStyle::Turtle && GetUpPhase == EBushidoGetUpPhase::Base);
	SetLooseTag(BushidoTags::State_GetUp_Rising, GetUpPhase == EBushidoGetUpPhase::Rising);
	SetLooseTag(BushidoTags::State_GetUp_Unsteady, GetUpPhase == EBushidoGetUpPhase::Unsteady);
	SetLooseTag(BushidoTags::State_Standing, GetUpPhase == EBushidoGetUpPhase::Unsteady);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bOnGround ? ECR_Ignore : ECR_Block);
	if (GetUpPhase == EBushidoGetUpPhase::Unsteady)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	else
	{
		GetCharacterMovement()->DisableMovement();
	}
	RefreshMoveSpeed();
}

const FBushidoGetUpVariant* ABushidoFighter::GetActiveGetUpVariant() const
{
	const TArray<FBushidoGetUpVariant>& Variants = GetDataOrDefault()->GetUpVariants;
	return Variants.IsValidIndex(GetUpVariantIndex) ? &Variants[GetUpVariantIndex] : nullptr;
}

void ABushidoFighter::ApplyGetUpVisual(EBushidoGetUpPhase Phase, EBushidoGetUpPhase Previous, float PhaseDuration)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	const FBushidoGetUpVariant* V = GetActiveGetUpVariant();
	UAnimMontage* Montage = V ? V->Montage.LoadSynchronous() : nullptr;
	if (!Anim || !Montage)
	{
		return;
	}
	const float Length = Montage->GetPlayLength();
	switch (Phase)
	{
	case EBushidoGetUpPhase::Turning:
	case EBushidoGetUpPhase::Base:
		// Pose da base congelada. Vindo do tropeco (Rising), volta com a transicao da montagem.
		if (Phase == EBushidoGetUpPhase::Turning || Previous == EBushidoGetUpPhase::Rising || !Anim->Montage_IsPlaying(Montage))
		{
			Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, FMath::Clamp(V->BaseTime, 0.f, Length));
			Anim->Montage_Pause(Montage);
		}
		break;
	case EBushidoGetUpPhase::Rising:
	{
		UAnimMontage* Rise = V->RiseMontage.IsNull() ? Montage : V->RiseMontage.LoadSynchronous();
		if (!Rise)
		{
			Rise = Montage;
		}
		const float RiseLength = Rise->GetPlayLength();
		const float From = FMath::Clamp(V->RiseStart, 0.f, RiseLength);
		const float To = FMath::Clamp(V->RiseEnd > V->RiseStart ? V->RiseEnd : RiseLength, From, RiseLength);
		Anim->Montage_Play(Rise, FMath::Max((To - From) / FMath::Max(PhaseDuration, 0.05f), 0.05f), EMontagePlayReturnType::MontageLength, From);
		break;
	}
	case EBushidoGetUpPhase::Unsteady:
	case EBushidoGetUpPhase::None:
		Anim->Montage_Stop(0.25f, Montage);
		if (UAnimMontage* Rise = V->RiseMontage.Get())
		{
			Anim->Montage_Stop(0.25f, Rise);
		}
		break;
	}
}

void ABushidoFighter::TickDownedState()
{
	UWorld* World = GetWorld();
	if (!World || IsKnockedOut())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const float DownedDuration = FMath::Max(GetDataOrDefault()->DownedDuration, 0.1f);
	if (GetUpPhase == EBushidoGetUpPhase::None)
	{
		if (Now - DownedAt < DownedDuration)
		{
			return;
		}
		GetUpStartAt = DownedAt + DownedDuration; // agendado, nao "agora": quadro lento nao empurra o resto
		GetUp();
		if (GetUpPhase == EBushidoGetUpPhase::None)
		{
			return;
		}
	}
	// Fase pelo tempo absoluto desde o inicio agendado.
	const double Elapsed = Now - GetUpStartAt;
	double End = 0.0;
	int32 Index = GetUpPlan.Steps.Num();
	for (int32 i = 0; i < GetUpPlan.Steps.Num(); ++i)
	{
		End += GetUpPlan.Steps[i].Duration;
		if (Elapsed < End)
		{
			Index = i;
			break;
		}
	}
	if (Index != GetUpStep)
	{
		EnterGetUpStep(Index);
	}
}

void ABushidoFighter::ResetGetUp()
{
	GetUpPhase = EBushidoGetUpPhase::None;
	GetUpStep = INDEX_NONE;
	GetUpStartAt = 0.0;
	SetLooseTag(BushidoTags::State_GetUp_Rising, false);
	SetLooseTag(BushidoTags::State_GetUp_Unsteady, false);
	SetLooseTag(BushidoTags::State_TurtlePosition, false);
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
		const FBushidoFallSettings& Fall = GetDataOrDefault()->Fall;
		if (GetUpPhase == EBushidoGetUpPhase::Base)
		{
			// Sentado na base / ajoelhado: tronco de pe, baixo (ate ~1 m da lona).
			const FVector Base = GetActorLocation();
			const float Canvas = Base.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			return FBushidoFallRules::SphereSegmentGap(Point, Radius, FVector(Base.X, Base.Y, Canvas + Fall.BodyHeight),
				FVector(Base.X, Base.Y, Canvas + 100.f), Fall.BodyRadius);
		}
		FVector Feet, Head;
		GetDownedBody(Feet, Head);
		return FBushidoFallRules::SphereSegmentGap(Point, Radius, Feet, Head, Fall.BodyRadius);
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	return FBushidoCombatRules::SphereCapsuleGap(Point, Radius, GetActorLocation(), Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight());
}

// ---------------------------------------------------------------- reacao ao golpe por fisica (so visual)

bool ABushidoFighter::StartFlinch(EBushidoFlinchPart Part, const FVector& Push, float Damage, bool bBlocked)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !MeshComp->GetPhysicsAsset() || !PhysicalAnimation || bRagdoll || !GetWorld())
	{
		return false;
	}
	EndFlinch();
	const FBushidoFlinchSettings& S = GetDataOrDefault()->Flinch;
	FlinchBone = FBushidoFallRules::FlinchBone(Part);
	FlinchBone2 = Part == EBushidoFlinchPart::Arms ? FName(TEXT("clavicle_r")) : NAME_None;
	FlinchElapsed = 0.f;
	FlinchDuration = FBushidoFallRules::FlinchDuration(Damage, S);

	FlinchCollisionProfile = MeshComp->GetCollisionProfileName();
	MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	PhysicalAnimation->SetSkeletalMeshComponent(MeshComp);
	FPhysicalAnimationData Muscle;
	Muscle.bIsLocalSimulation = true;
	Muscle.OrientationStrength = S.MuscleStrength;
	Muscle.AngularVelocityStrength = S.MuscleStrength * 0.1f;
	Muscle.PositionStrength = 0.f;
	Muscle.VelocityStrength = 0.f;
	const FVector Velocity = Push * FBushidoFallRules::FlinchSpeed(Damage, bBlocked, S);
	for (const FName& Bone : { FlinchBone, FlinchBone2 })
	{
		if (Bone.IsNone())
		{
			continue;
		}
		PhysicalAnimation->ApplyPhysicalAnimationSettingsBelow(Bone, Muscle, true);
		MeshComp->SetAllBodiesBelowSimulatePhysics(Bone, true, true);
		MeshComp->SetAllBodiesBelowPhysicsBlendWeight(Bone, 0.f, false, true);
	}
	// O empurrao vai no primeiro passo: no mesmo quadro o corpo ainda e cinematico e ignora o impulso.
	FlinchVelocity = Velocity;
	bFlinchImpulsePending = true;
	GetWorld()->GetTimerManager().SetTimer(FlinchTimer, this, &ABushidoFighter::TickFlinch, FallStep, true);
	return true;
}

void ABushidoFighter::TickFlinch()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (bFlinchImpulsePending && MeshComp)
	{
		bFlinchImpulsePending = false;
		for (const FName& Bone : { FlinchBone, FlinchBone2 })
		{
			if (!Bone.IsNone())
			{
				MeshComp->AddImpulseToAllBodiesBelow(FlinchVelocity, Bone, true, true);
			}
		}
	}
	FlinchElapsed += FallStep;
	const float Weight = FBushidoFallRules::FlinchWeight(FlinchElapsed, FlinchDuration);
	if (!MeshComp || bRagdoll || Weight <= 0.f)
	{
		EndFlinch();
		return;
	}
	for (const FName& Bone : { FlinchBone, FlinchBone2 })
	{
		if (!Bone.IsNone())
		{
			MeshComp->SetAllBodiesBelowPhysicsBlendWeight(Bone, Weight, false, true);
		}
	}
}

void ABushidoFighter::EndFlinch()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FlinchTimer);
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && !bRagdoll)
	{
		for (const FName& Bone : { FlinchBone, FlinchBone2 })
		{
			if (!Bone.IsNone())
			{
				MeshComp->SetAllBodiesBelowSimulatePhysics(Bone, false, true);
				MeshComp->SetAllBodiesBelowPhysicsBlendWeight(Bone, 0.f, false, true);
			}
		}
		if (!FlinchBone.IsNone() && !FlinchCollisionProfile.IsNone())
		{
			MeshComp->SetCollisionProfileName(FlinchCollisionProfile);
		}
	}
	FlinchBone = NAME_None;
	FlinchBone2 = NAME_None;
}

// ---------------------------------------------------------------- queda por fisica (so visual)

bool ABushidoFighter::StartPhysicsFall()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !MeshComp->GetPhysicsAsset() || !PhysicalAnimation || !GetWorld())
	{
		return false;
	}
	EndFlinch();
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
	const float TurningTime = GetUpPlan.Steps.Num() > 0 ? GetUpPlan.Steps[0].Duration : 0.f;
	const float BlendTime = FMath::Max(FMath::Max(GetDataOrDefault()->Fall.GetUpBlendTime, TurningTime), FallStep);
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

	// Queixo: golpe na cabeca atordoa; em 1 as pernas cedem mesmo com consciencia sobrando.
	bool bLegsGiveOut = false;
	if (Outcome.Damage > 0.f && Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Head) && Vitals)
	{
		const float NewDaze = FBushidoDazeRules::AfterHeadHit(Vitals->GetDaze(), Outcome.Damage, GetDataOrDefault()->Chin);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetDazeAttribute(), NewDaze);
		LastHeadHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		bLegsGiveOut = FBushidoDazeRules::LegsGiveOut(NewDaze);
		RefreshMoveSpeed();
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

	// Reacao: fisica na parte atingida (reserva: montagem).
	if (!IsDowned() && !IsKnockedOut() && Attacker)
	{
		const float Side = FVector::DotProduct(Attacker->GetStrikePoint(Spec) - GetActorLocation(), GetActorRightVector());
		const EBushidoFlinchPart Part = FBushidoFallRules::FlinchPart(Outcome.bBlocked, Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Head),
			Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Leg), Side);
		const FVector Push = (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
		const float Raw = Spec.Damage;
		if (!(GetDataOrDefault()->Flinch.bPhysicsFlinch && StartFlinch(Part, Push, Raw, Outcome.bBlocked)) && !Outcome.bBlocked)
		{
			PlayReaction(GetDataOrDefault()->HitReactMontage);
		}
	}

	OnHitReceived.Broadcast(this, Attacker, Outcome.Damage, Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Head),
		Spec.Region.MatchesTagExact(BushidoTags::Damage_Region_Leg));

	if (bLegsGiveOut && !IsDowned() && !IsKnockedOut())
	{
		const float Before = Vitals->GetHealth();
		UE_LOG(LogBushido, Log, TEXT("%s: as pernas cederam (atordoamento no maximo, consciencia %.0f)"), *GetName(), Before);
		EnterDowned();
		// Caiu pelas pernas, nao pela consciencia: nao perde a consciencia que tinha.
		if (Before > Vitals->GetHealth())
		{
			AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Before);
		}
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
	const bool bUnsteady = AbilitySystem && AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_GetUp_Unsteady);
	GetCharacterMovement()->MaxWalkSpeed = Data->WalkSpeed * (IsGuarding() ? Data->GuardWalkSpeedMultiplier : 1.f)
		* (bUnsteady ? Data->GetUpRules.UnsteadySpeed : 1.f)
		* FBushidoDazeRules::MoveSpeedMultiplier(Vitals ? Vitals->GetDaze() : 0.f, Data->Chin);
}

void ABushidoFighter::SetGuardTag(const FGameplayTag& Tag, bool bEnabled)
{
	if ((IsDowned() || GetUpPhase == EBushidoGetUpPhase::Rising) && bEnabled)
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
	const FVector2D Stick = Value.Get<FVector2D>(); // (direita, frente)
	ApplyMoveInput(FVector2D(Stick.Y, Stick.X));
}

void ABushidoFighter::ApplyMoveInput(const FVector2D& Axis)
{
	if (IsDowned() || GetUpPhase == EBushidoGetUpPhase::Rising || (AbilitySystem && AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_RoundBreak)))
	{
		return;
	}
	// Axis = (frente, direita) em relacao ao lutador; o controle chega como (direita, frente) e e convertido em Input_Move.
	AddMovementInput(GetActorForwardVector(), Axis.X);
	AddMovementInput(GetActorRightVector(), Axis.Y);
}

void ABushidoFighter::Input_GuardHighStarted() { SetGuardTag(BushidoTags::State_Guard_High, true); }
void ABushidoFighter::Input_GuardHighCompleted() { SetGuardTag(BushidoTags::State_Guard_High, false); }
void ABushidoFighter::Input_GuardLowStarted() { SetGuardTag(BushidoTags::State_Guard_Low, true); }
void ABushidoFighter::Input_GuardLowCompleted() { SetGuardTag(BushidoTags::State_Guard_Low, false); }

void ABushidoFighter::Input_Strike(EBushidoStrikeType Type)
{
	HandleStrikeInput(Type);
}

ABushidoFighter::~ABushidoFighter() = default;

void ABushidoFighter::SetGuard(bool bHigh, bool bLow)
{
	SetGuardTag(BushidoTags::State_Guard_High, bHigh);
	SetGuardTag(BushidoTags::State_Guard_Low, bLow);
}

void ABushidoFighter::ResetForScenario()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(GetUpTimer);
	}
	ResetGetUp();
	EndPhysics();
	StopAnimMontage();
	InputBuffer.Clear();
	if (AbilitySystem && Vitals)
	{
		AbilitySystem->CancelAllAbilities();
		for (const FGameplayTag& Tag : { FGameplayTag(BushidoTags::State_Ground_Downed), FGameplayTag(BushidoTags::State_KnockedOut),
			FGameplayTag(BushidoTags::State_Guard_High), FGameplayTag(BushidoTags::State_Guard_Low), FGameplayTag(BushidoTags::State_Exhausted) })
		{
			SetLooseTag(Tag, false);
		}
		SetLooseTag(BushidoTags::State_Standing, true);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHealthAttribute(), Vitals->GetMaxHealth());
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetStaminaAttribute(), Vitals->GetMaxStamina());
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHeadDamageAttribute(), 0.f);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetBodyDamageAttribute(), 0.f);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetLegDamageAttribute(), 0.f);
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetDazeAttribute(), 0.f);
	}
	LegDamageLeft = LegDamageRight = 0.f;
	LastHitPush = FVector2D(-1.f, 0.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	RefreshMoveSpeed();
}

void ABushidoFighter::TickScenario()
{
#if !UE_BUILD_SHIPPING
	const FString Wanted = CVarScenario.GetValueOnGameThread();
	UWorld* World = GetWorld();
	if (Wanted.IsEmpty() || !World || !Opponent.IsValid())
	{
		ScenarioRunner.Reset();
		ScenarioName.Reset();
		return;
	}
	const double Now = World->GetTimeSeconds();
	const bool bRestart = ScenarioRunner && !ScenarioRunner->Update(static_cast<float>(Now - ScenarioStart)) && CVarScenarioLoop.GetValueOnGameThread() > 0
		&& Now - ScenarioStart > ScenarioAsset->Duration + 1.5;
	if (Wanted != ScenarioName || bRestart)
	{
		const FString Path = FString::Printf(TEXT("/Game/Bushido/Scenarios/%s.%s"), *Wanted, *Wanted);
		const UBushidoFightScenario* Loaded = LoadObject<UBushidoFightScenario>(nullptr, *Path);
		ScenarioName = Wanted;
		if (!Loaded)
		{
			UE_LOG(LogBushido, Warning, TEXT("Cenario nao encontrado: %s"), *Path);
			ScenarioRunner.Reset();
			return;
		}
		ScenarioAsset.Reset(Loaded);
		const ABushidoGameMode* GM = World->GetAuthGameMode<ABushidoGameMode>();
		const FVector Center = (GM ? GM : GetDefault<ABushidoGameMode>())->GetRingCenter();
		ScenarioRunner = MakeUnique<FBushidoScenarioRunner>(Loaded, this, Opponent.Get(), Center);
		ScenarioRunner->Setup();
		ScenarioStart = Now;
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->SetViewTarget(this); // o cenario usa a camera dele (do lutador), nao a de transmissao
		}
		if (CameraBoom)
		{
			const bool bClose = Loaded->Camera == EBushidoScenarioCamera::Close;
			const bool bSide = Loaded->Camera != EBushidoScenarioCamera::Behind;
			CameraBoom->SetRelativeRotation(bSide ? FRotator(bClose ? -20.f : -8.f, 90.f, 0.f) : FRotator(-12.f, 0.f, 0.f));
			CameraBoom->TargetArmLength = bClose ? 380.f : (bSide ? 520.f : 420.f);
			CameraBoom->SocketOffset = bSide ? FVector(0.f, bClose ? -120.f : -150.f, 40.f) : FVector(0.f, 90.f, 70.f);
		}
	}
#endif
}

void ABushidoFighter::SetRoundBreak(bool bBreak)
{
	SetLooseTag(BushidoTags::State_RoundBreak, bBreak);
	if (bBreak)
	{
		SetGuard(false, false);
		InputBuffer.Clear();
	}
}

bool ABushidoFighter::IsAgainstRopes() const
{
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(BushidoTags::State_AgainstRopes);
}

void ABushidoFighter::TickRopes()
{
	// Cordas elasticas (regra deterministica em passo fixo): cedem ate MaxGive e devolvem como mola.
	UWorld* World = GetWorld();
	if (!World || !AbilitySystem || bRagdoll || IsDowned() || GetCharacterMovement()->MovementMode == MOVE_None)
	{
		SetLooseTag(BushidoTags::State_AgainstRopes, false);
		return;
	}
	const ABushidoGameMode* GM = World->GetAuthGameMode<ABushidoGameMode>();
	const ABushidoGameMode* Ring = GM ? GM : GetDefault<ABushidoGameMode>();
	const FBushidoRopeSettings& S = Ring->GetRopeSettings();
	const FVector2D Center(Ring->GetRingCenter());
	const FVector Loc = GetActorLocation();
	const FBushidoRopeContact Contact = FBushidoRopeRules::Contact(FVector2D(Loc), Center, Ring->GetRingHalfSize(), S.BodyRadius);
	SetLooseTag(BushidoTags::State_AgainstRopes, Contact.Penetration > 0.f);
	if (Contact.Penetration <= 0.f)
	{
		return;
	}
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const FVector Inward(Contact.Inward.X, Contact.Inward.Y, 0.f);
	const FVector2D Clamped = FBushidoRopeRules::Clamp(FVector2D(Loc), Center, Ring->GetRingHalfSize(), S);
	if (!Clamped.Equals(FVector2D(Loc), 0.01))
	{
		// Limite duro: a corda nao cede mais; corta a velocidade para fora.
		SetActorLocation(FVector(Clamped.X, Clamped.Y, Loc.Z), false, nullptr, ETeleportType::TeleportPhysics);
		const double Outward = -FVector::DotProduct(Move->Velocity, Inward);
		if (Outward > 0.0)
		{
			Move->Velocity += Inward * Outward;
		}
	}
	// Mola como comando de movimento para dentro: andar contra a corda equilibra quando ela cede MaxGive; parado, ela devolve.
	const FVector2D Push = FBushidoRopeRules::PushBack(Contact, S);
	AddMovementInput(FVector(Push.X, Push.Y, 0.f), 1.f, true);
}

void ABushidoFighter::ApplyPersistentDamage(float Head, float Body, float LegLeft, float LegRight)
{
	if (!AbilitySystem)
	{
		return;
	}
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetHeadDamageAttribute(), Head);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetBodyDamageAttribute(), Body);
	AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetLegDamageAttribute(), LegLeft + LegRight);
	SetLegDamage(LegLeft, LegRight);
	// Quem ja apanhou muito na cabeca entra com o queixo "aberto" (ate 0,3 de atordoamento).
	SetDaze(FMath::Min(Head * 0.002f, 0.3f));
	UE_LOG(LogBushido, Log, TEXT("%s: entra com dano do GP (cabeca %.0f, corpo %.0f, pernas %.0f/%.0f)"), *GetName(), Head, Body, LegLeft, LegRight);
}

float ABushidoFighter::GetDaze() const
{
	return Vitals ? Vitals->GetDaze() : 0.f;
}

void ABushidoFighter::SetDaze(float Value)
{
	if (AbilitySystem)
	{
		AbilitySystem->SetNumericAttributeBase(UBushidoVitalsAttributeSet::GetDazeAttribute(), FMath::Clamp(Value, 0.f, 1.f));
	}
	LastHeadHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	RefreshMoveSpeed();
}

float ABushidoFighter::GetStrikeTimeMultiplier() const
{
	return FBushidoDazeRules::StrikeTimeMultiplier(GetDaze(), GetDataOrDefault()->Chin);
}

void ABushidoFighter::ApplyDazeSway()
{
	// So visual: o corpo balanca a partir dos pes (a raiz da malha fica na lona), mais forte quanto mais grogue.
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || bRagdoll || IsDowned() || GetUpPhase == EBushidoGetUpPhase::Turning || GetUpPhase == EBushidoGetUpPhase::Base)
	{
		return;
	}
	const UBushidoFighterData* Data = GetDataOrDefault();
	const float Amount = FBushidoDazeRules::Wobble(GetDaze(), Data->Chin) * Data->Chin.SwayDegrees;
	const double T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const FRotator Sway(FMath::Sin(T * 1.1 + 0.6) * Amount * 0.5f, 0.f, FMath::Sin(T * 1.7) * Amount);
	MeshComp->SetRelativeRotation(Data->MeshRotation + Sway);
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
