// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventureCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "../Components/TransformationComponent.h"
#include "../Components/AdsorptionComponent.h"
#include "../Projectiles/ColaCanProjectile.h"
#include "../Utils/AdventureLog.h"
#include "../Events/AdventureEventBus.h"

AAdventureCharacter::AAdventureCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 700.0f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
    GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 100.0f);
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 10.0f;
    CameraBoom->CameraLagMaxDistance = 50.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    TransformationComp = CreateDefaultSubobject<UTransformationComponent>(TEXT("TransformationComp"));
    AdsorptionComp = CreateDefaultSubobject<UAdsorptionComponent>(TEXT("AdsorptionComp"));

    CurrentState = ECharacterState::Normal;
}

void AAdventureCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (NormalMesh && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(NormalMesh);
    }
}

void AAdventureCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (APlayerController* PlayerController = Cast<APlayerController>(NewController))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
        {
            // 如果蓝图没有赋值，尝试从路径加载
            if (!DefaultMappingContext)
            {
                DefaultMappingContext = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Default.IMC_Default"));
                UE_LOG(LogTemp, Warning, TEXT("Auto-loaded IMC_Default: %s"), DefaultMappingContext ? TEXT("SUCCESS") : TEXT("FAILED"));
            }
            
            if (DefaultMappingContext)
            {
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
                UE_LOG(LogTemp, Warning, TEXT("Mapping context added successfully!"));
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("DefaultMappingContext is NULL! Please assign IMC_Default in BP_AdventureCharacter."));
            }
        }
    }
}

void AAdventureCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    CheckVoidFall();
}

void AAdventureCharacter::SetRespawnLocation(const FVector& NewLocation)
{
    RespawnLocation = NewLocation;
    bHasCheckpoint = true;
    
    ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Info, 
        FString::Printf(TEXT("Checkpoint set at %s"), *NewLocation.ToString()), this);
}

FVector AAdventureCharacter::GetRespawnLocation() const
{
    if (bHasCheckpoint && !RespawnLocation.IsZero())
    {
        // 有经过重生点，使用最后一个重生点
        return RespawnLocation;
    }
    
    // 没有重生点，寻找PlayerStart
    AActor* PlayerStart = UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass());
    if (PlayerStart)
    {
        return PlayerStart->GetActorLocation();
    }
    
    // 如果找不到PlayerStart，返回当前位置（向上提升）
    FVector FallbackLocation = GetActorLocation();
    FallbackLocation.Z = 100.0f;
    return FallbackLocation;
}

void AAdventureCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAdventureCharacter::Move);
        EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAdventureCharacter::Look);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
        EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AAdventureCharacter::OnFirePressed);
        EnhancedInputComponent->BindAction(ToggleSkillAction, ETriggerEvent::Started, this, &AAdventureCharacter::ToggleSkillFormActive);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to find Enhanced Input Component!"));
    }
}

void AAdventureCharacter::Move(const FInputActionValue& Value)
{
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        const FRotator Rotation = Controller->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
        const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

        AddMovementInput(ForwardDirection, MovementVector.Y);
        AddMovementInput(RightDirection, MovementVector.X);
    }
}

void AAdventureCharacter::Look(const FInputActionValue& Value)
{
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        AddControllerYawInput(LookAxisVector.X);
        AddControllerPitchInput(LookAxisVector.Y);
    }
}

void AAdventureCharacter::TransformToSkillForm()
{
    ADVENTURE_LOG_TRANSFORM_CONTEXT(EAdventureLogLevel::Info, TEXT("TransformToSkillForm called"), this);
    
    if (CurrentState == ECharacterState::SkillForm)
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Warning, TEXT("TransformToSkillForm: Already in SkillForm state"));
        return;
    }

    if (CurrentState == ECharacterState::Transforming)
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Warning, TEXT("TransformToSkillForm: Already transforming"));
        return;
    }

    ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("TransformToSkillForm: Starting transformation..."));
    CurrentState = ECharacterState::Transforming;

    if (SkillFormMesh && GetMesh())
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("TransformToSkillForm: Setting SkillFormMesh"));
        GetMesh()->SetSkeletalMesh(SkillFormMesh);
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("TransformToSkillForm: SkillFormMesh set successfully"));
    }
    else
    {
        if (!SkillFormMesh)
        {
            ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Error, TEXT("TransformToSkillForm: SkillFormMesh is NULL!"));
        }
        if (!GetMesh())
        {
            ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Error, TEXT("TransformToSkillForm: GetMesh() returned NULL!"));
        }
    }

    if (GetCharacterMovement())
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, FString::Printf(TEXT("TransformToSkillForm: Setting walk speed to %f"), SkillFormWalkSpeed));
        GetCharacterMovement()->MaxWalkSpeed = SkillFormWalkSpeed;
    }

    CurrentState = ECharacterState::SkillForm; // 初始为收起状态
    ADVENTURE_LOG_TRANSFORM_CONTEXT(EAdventureLogLevel::Info, TEXT("TransformToSkillForm: Transformation complete!"), this);

    if (TransformationComp)
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("TransformToSkillForm: Broadcasting OnTransformationComplete"));
        TransformationComp->OnTransformationComplete.Broadcast();
    }
    else
    {
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Warning, TEXT("TransformToSkillForm: TransformationComp is NULL"));
    }
}

void AAdventureCharacter::TransformToNormal()
{
    if (CurrentState == ECharacterState::Normal || CurrentState == ECharacterState::Transforming)
    {
        return;
    }

    CurrentState = ECharacterState::Transforming;

    if (NormalMesh && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(NormalMesh);
    }

    GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
    CurrentState = ECharacterState::Normal;
}

void AAdventureCharacter::ToggleSkillFormActive()
{
    UE_LOG(LogTemp, Warning, TEXT("ToggleSkillFormActive called! CurrentState=%d, IsInSkillForm=%s"), 
        (int32)CurrentState, IsInSkillForm() ? TEXT("true") : TEXT("false"));
    
    if (!IsInSkillForm())
    {
        // 只有在技能形态下才能切换
        UE_LOG(LogTemp, Warning, TEXT("ToggleSkillFormActive: Not in skill form, ignoring"));
        return;
    }

    if (CurrentState == ECharacterState::SkillForm)
    {
        // 收起 -> 举起
        CurrentState = ECharacterState::SkillFormActive;
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("ToggleSkillFormActive: 举起武器"));
        
        // 切换为越肩视角 - 角色在屏幕左侧，视角从右肩上方看出去
        if (CameraBoom)
        {
            CameraBoom->TargetArmLength = 200.0f; // 短臂长，靠近角色
            CameraBoom->SocketOffset = FVector(0.0f, 90.0f, 100.0f); // (前, 右, 上) - 右肩后方偏移
            CameraBoom->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f)); // 略微向左转，让角色在屏幕左侧
        }
        
        // 越肩视角下鼠标控制角色转向
        bUseControllerRotationYaw = true;
        if (GetCharacterMovement())
        {
            GetCharacterMovement()->bOrientRotationToMovement = false; // 不自动转向移动方向
        }
        
    }
    else if (CurrentState == ECharacterState::SkillFormActive)
    {
        // 举起 -> 收起
        CurrentState = ECharacterState::SkillForm;
        ADVENTURE_LOG_TRANSFORM(EAdventureLogLevel::Info, TEXT("ToggleSkillFormActive: 收起武器"));
        
        // 恢复普通第三人称视角（与Normal状态一致）
        if (CameraBoom)
        {
            CameraBoom->TargetArmLength = 400.0f; // 默认距离
            CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 100.0f); // 无偏移
            CameraBoom->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f)); // 恢复默认旋转
        }
        
        // 恢复普通视角的旋转控制
        bUseControllerRotationYaw = false;
        if (GetCharacterMovement())
        {
            GetCharacterMovement()->bOrientRotationToMovement = true; // 自动转向移动方向
        }
        
    }
}

void AAdventureCharacter::OnFirePressed()
{
    // 只有在举起武器状态下才能发射
    if (CurrentState == ECharacterState::SkillFormActive)
    {
        FireColaCan();
    }
}

void AAdventureCharacter::FireColaCan()
{
    if (GetWorld()->GetTimeSeconds() - LastFireTime < FireCooldown)
    {
        return;
    }

    if (!ColaCanClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("ColaCanClass not set!"));
        return;
    }

    // 获取玩家控制器
    APlayerController* PlayerController = Cast<APlayerController>(GetController());
    FVector LaunchDirection;
    FVector SpawnLocation;
    
    if (PlayerController && PlayerController->PlayerCameraManager)
    {
        // 从相机位置向前发射
        FVector CameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
        FRotator CameraRotation = PlayerController->PlayerCameraManager->GetCameraRotation();
        
        // 发射位置：相机前方一点
        SpawnLocation = CameraLocation + CameraRotation.Vector() * 30.0f;
        
        // 发射方向：相机朝向
        LaunchDirection = CameraRotation.Vector();
    }
    else
    {
        // 回退到角色前方发射
        LaunchDirection = GetActorForwardVector();
        SpawnLocation = GetActorLocation() + GetActorForwardVector() * ProjectileSpawnOffset.X + FVector(0, 0, ProjectileSpawnOffset.Z);
    }
    
    FRotator SpawnRotation = LaunchDirection.Rotation();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = GetInstigator();
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AColaCanProjectile* Projectile = GetWorld()->SpawnActor<AColaCanProjectile>(ColaCanClass, SpawnLocation, SpawnRotation, SpawnParams);

    if (Projectile)
    {
        Projectile->FireInDirection(LaunchDirection);
        UE_LOG(LogTemp, Log, TEXT("ColaCan fired from %s in direction %s"), *SpawnLocation.ToString(), *LaunchDirection.ToString());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to spawn ColaCan projectile!"));
    }

    LastFireTime = GetWorld()->GetTimeSeconds();
}

void AAdventureCharacter::CheckVoidFall()
{
    if (bIsDead)
    {
        return;
    }

    if (GetActorLocation().Z < VoidThreshold)
    {
        ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Warning, TEXT("Character fell into void! Setting health to 0."), this);
        // 虚空坠落时将血量设为零，触发死亡逻辑
        CurrentHealth = 0.0f;
        Die();
    }
}

float AAdventureCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (bIsDead)
    {
        return 0.0f;
    }

    float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.0f, MaxHealth);

    ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Warning, FString::Printf(TEXT("Character took %.1f damage, Health: %.1f/%.1f"), ActualDamage, CurrentHealth, MaxHealth), this);

    // 触发血量变化事件
    if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(this))
    {
        FAdventureEventData EventData;
        EventData.EventType = EAdventureEventType::PlayerHealthChanged;
        EventData.Description = FString::Printf(TEXT("Health: %.0f / %.0f"), CurrentHealth, MaxHealth);
        EventData.FloatValue = CurrentHealth;
        EventData.Instigator = DamageCauser;
        EventData.Target = this;
        EventBus->TriggerEvent(EventData);
    }

    if (CurrentHealth <= 0.0f)
    {
        Die();
    }

    return ActualDamage;
}

void AAdventureCharacter::Die()
{
    if (bIsDead)
    {
        return;
    }

    bIsDead = true;
    ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Error, TEXT("Character died!"), this);

    // 触发玩家死亡事件
    if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(this))
    {
        FAdventureEventData EventData;
        EventData.EventType = EAdventureEventType::PlayerDied;
        EventData.Description = TEXT("Player Died");
        EventData.Target = this;
        EventBus->TriggerEvent(EventData);

        // 显示死亡通知
        EventBus->ShowNotification(FText::FromString(TEXT("你阵亡了！")), 2.0f);
    }

    // 播放死亡效果
    if (DeathEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DeathEffect, GetActorLocation());
    }
    if (DeathSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DeathSound, GetActorLocation());
    }

    // 禁用移动和碰撞
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // 隐藏角色
    GetMesh()->SetVisibility(false);

    // 延迟重生
    GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &AAdventureCharacter::Respawn, RespawnDelay, false);
}

void AAdventureCharacter::Respawn()
{
    ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Info, TEXT("Character respawning..."), this);

    // 重置血量
    CurrentHealth = MaxHealth;
    bIsDead = false;

    // 注意：保留当前技能状态，不重置为Normal
    // 根据当前状态恢复对应的网格和速度
    if (IsInSkillForm())
    {
        if (SkillFormMesh && GetMesh())
        {
            GetMesh()->SetSkeletalMesh(SkillFormMesh);
        }
        GetCharacterMovement()->MaxWalkSpeed = SkillFormWalkSpeed;
        
        // 如果重生前是举起状态，恢复为收起状态（但保持技能形态）
        if (CurrentState == ECharacterState::SkillFormActive)
        {
            CurrentState = ECharacterState::SkillForm;
            // 恢复普通第三人称视角
            if (CameraBoom)
            {
                CameraBoom->TargetArmLength = 400.0f;
                CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 100.0f);
                CameraBoom->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
            }
            // 恢复旋转控制
            bUseControllerRotationYaw = false;
            if (GetCharacterMovement())
            {
                GetCharacterMovement()->bOrientRotationToMovement = true;
            }
        }
        
        ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Info, TEXT("Respawned with SkillForm state preserved"), this);
    }
    else
    {
        if (NormalMesh && GetMesh())
        {
            GetMesh()->SetSkeletalMesh(NormalMesh);
        }
        GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
    }

    // 传送到重生点（使用新的逻辑）
    FVector SpawnLocation = GetRespawnLocation();
    SetActorLocation(SpawnLocation);

    // 重新启用碰撞和移动
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GetMesh()->SetVisibility(true);

    // 触发重生事件
    if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(this))
    {
        FAdventureEventData EventData;
        EventData.EventType = EAdventureEventType::PlayerRespawned;
        EventData.Description = FString::Printf(TEXT("Player respawned at %s"), *SpawnLocation.ToString());
        EventData.Target = this;
        EventBus->TriggerEvent(EventData);
    }

    ADVENTURE_LOG_CHAR_CONTEXT(EAdventureLogLevel::Info, 
        FString::Printf(TEXT("Character respawned at %s (Checkpoint: %s, State: %s)"), 
            *SpawnLocation.ToString(), 
            bHasCheckpoint ? TEXT("Yes") : TEXT("No"),
            *UEnum::GetValueAsString(CurrentState)), this);
}
