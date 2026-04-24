// Copyright Epic Games, Inc. All Rights Reserved.

#include "BaseEnemy.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "../Characters/AdventureCharacter.h"
#include "../AI/EnemyAIController.h"
#include "../UI/EnemyHealthWidget.h"
#include "../Events/AdventureEventBus.h"

ABaseEnemy::ABaseEnemy(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;

    CurrentState = EEnemyState::Idle;
    CurrentHealth = 100.0f;
    
    // 初始化Stats默认值
    Stats.MaxHealth = 100.0f;
    Stats.MoveSpeed = 300.0f;
    Stats.AttackDamage = 20.0f;
    Stats.AttackRange = 150.0f;
    Stats.AttackCooldown = 2.0f;
    Stats.DetectionRange = 800.0f;
    Stats.StunDuration = 1.0f;

    GetCharacterMovement()->MaxWalkSpeed = Stats.MoveSpeed;

    // 启用碰撞检测，用于触碰伤害
    GetCapsuleComponent()->SetGenerateOverlapEvents(true);
    GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ABaseEnemy::OnCapsuleOverlapBegin);
    
    // 关键：设置AI控制方式
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    
    // 使用自定义EnemyAIController
    AIControllerClass = AEnemyAIController::StaticClass();
    
    // 创建血量条Widget组件
    HealthBarWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidget"));
    HealthBarWidget->SetupAttachment(GetMesh());
    HealthBarWidget->SetRelativeLocation(HealthBarOffset);
    HealthBarWidget->SetWidgetSpace(EWidgetSpace::Screen);  // 屏幕空间，始终面向相机
    HealthBarWidget->SetDrawSize(FVector2D(150.0f, 40.0f));
    HealthBarWidget->SetVisibility(false);  // 默认隐藏，在BeginPlay中根据设置显示
    
    // 注意：构造函数中GetName()在CDO时返回Default__XXX
    // 只有在游戏世界中的实例才会有正确的名称
}

void ABaseEnemy::BeginPlay()
{
    UE_LOG(LogTemp, Error, TEXT("*** ENEMY BEGINPLAY START: %s ***"), *GetName());
    UE_LOG(LogTemp, Error, TEXT("  World IsValid: %s"), GetWorld() ? TEXT("Yes") : TEXT("No"));
    UE_LOG(LogTemp, Error, TEXT("  World Name: %s"), GetWorld() ? *GetWorld()->GetName() : TEXT("NULL"));
    UE_LOG(LogTemp, Error, TEXT("  HasAuthority: %s"), HasAuthority() ? TEXT("Yes") : TEXT("No"));
    
    Super::BeginPlay();

    UE_LOG(LogTemp, Error, TEXT("*** ENEMY BEGINPLAY SUCCESS: %s ***"), *GetName());
    UE_LOG(LogTemp, Warning, TEXT("========================================"));
    UE_LOG(LogTemp, Warning, TEXT("Enemy %s BeginPlay!"), *GetName());
    
    // 安全检查
    if (!IsValid(this))
    {
        UE_LOG(LogTemp, Error, TEXT("  ERROR: Enemy is not valid!"));
        return;
    }
    
    if (IsPendingKillPending())
    {
        UE_LOG(LogTemp, Error, TEXT("  ERROR: Enemy is pending kill!"));
        return;
    }
    
    if (!GetWorld())
    {
        UE_LOG(LogTemp, Error, TEXT("  ERROR: World is NULL!"));
        return;
    }
    
    UE_LOG(LogTemp, Warning, TEXT("  Location: %s"), *GetActorLocation().ToString());
    UE_LOG(LogTemp, Warning, TEXT("  IsValid: Yes"));
    UE_LOG(LogTemp, Warning, TEXT("  IsPendingKill: No"));
    UE_LOG(LogTemp, Warning, TEXT("  World: %s"), *GetWorld()->GetName());

    // 使用蓝图中设置的Stats值，如果没有设置则使用默认值
    if (Stats.MaxHealth <= 0.0f)
    {
        Stats.MaxHealth = 100.0f;
    }
    CurrentHealth = Stats.MaxHealth;
    
    UE_LOG(LogTemp, Warning, TEXT("  Health: %.1f/%.1f"), CurrentHealth, Stats.MaxHealth);

    // 检查Mesh
    if (GetMesh())
    {
        UE_LOG(LogTemp, Warning, TEXT("  Mesh: %s"), *GetMesh()->GetName());
        UE_LOG(LogTemp, Warning, TEXT("  Mesh Visible: %s"), GetMesh()->IsVisible() ? TEXT("Yes") : TEXT("No"));
        UE_LOG(LogTemp, Warning, TEXT("  Mesh SkeletalMesh: %s"), GetMesh()->GetSkeletalMeshAsset() ? *GetMesh()->GetSkeletalMeshAsset()->GetName() : TEXT("NULL"));
        
        int32 MaterialCount = GetMesh()->GetNumMaterials();
        UE_LOG(LogTemp, Warning, TEXT("  Material Count: %d"), MaterialCount);
        
        for (int32 i = 0; i < MaterialCount; ++i)
        {
            OriginalMaterials.Add(GetMesh()->GetMaterial(i));
        }
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("  Mesh: NULL - 这会导致敌人不可见！"));
    }
    
    // 检查CapsuleComponent
    if (GetCapsuleComponent())
    {
        UE_LOG(LogTemp, Warning, TEXT("  Capsule: %s"), *GetCapsuleComponent()->GetName());
        UE_LOG(LogTemp, Warning, TEXT("  Capsule Collision: %d"), (int32)GetCapsuleComponent()->GetCollisionEnabled());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("  Capsule: NULL"));
    }
    
    // 检查Controller
    if (GetController())
    {
        UE_LOG(LogTemp, Warning, TEXT("  Controller: %s"), *GetController()->GetName());
        UE_LOG(LogTemp, Warning, TEXT("  Controller Class: %s"), *GetController()->GetClass()->GetName());
        
        // 检查是否是正确的AIController
        AEnemyAIController* EnemyAI = Cast<AEnemyAIController>(GetController());
        if (!EnemyAI)
        {
            UE_LOG(LogTemp, Error, TEXT("  WARNING: Controller is not EnemyAIController!"));
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("  Controller: NULL (AI将在之后自动分配)"));
    }
    
    // 检查AIControllerClass设置
    UE_LOG(LogTemp, Warning, TEXT("  AIControllerClass: %s"), AIControllerClass ? *AIControllerClass->GetName() : TEXT("NULL"));
    
    // 检查是否立即触发虚空检测
    if (GetActorLocation().Z < VoidThreshold)
    {
        UE_LOG(LogTemp, Error, TEXT("  WARNING: Spawned below void threshold! Z=%.1f, Threshold=%.1f"), 
            GetActorLocation().Z, VoidThreshold);
    }
    
    UE_LOG(LogTemp, Warning, TEXT("========================================"));
    
    // 初始化血量条Widget
    if (HealthBarWidget && HealthBarWidgetClass)
    {
        HealthBarWidget->SetWidgetClass(HealthBarWidgetClass);
        HealthBarWidget->InitWidget();
        
        // 初始化血量显示
        UpdateHealthBar();
        
        // 根据设置显示/隐藏
        HealthBarWidget->SetVisibility(bShowHealthBar);
    }
}

void ABaseEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    UE_LOG(LogTemp, Error, TEXT("*** ENEMY ENDPLAY: %s, Reason: %d ***"), *GetName(), (int32)EndPlayReason);
    
    Super::EndPlay(EndPlayReason);
}

void ABaseEnemy::Tick(float DeltaTime)
{
    // 添加Tick日志（每60帧一次，避免日志过多）
    static int32 TickCounter = 0;
    TickCounter++;
    if (TickCounter % 60 == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Enemy %s Tick #%d - State: %d, Location: %s"),
            *GetName(), TickCounter, (int32)CurrentState, *GetActorLocation().ToString());
    }
    
    Super::Tick(DeltaTime);

    CheckVoidFall();

    if (CurrentState == EEnemyState::Dead)
    {
        return;
    }

    if (CurrentState == EEnemyState::Stunned)
    {
        StunTimer -= DeltaTime;
        if (StunTimer <= 0.0f)
        {
            OnStunEnded();
        }
        return;
    }

    if (AttackCooldownTimer > 0.0f)
    {
        AttackCooldownTimer -= DeltaTime;
    }

    UpdateAI(DeltaTime);
    
    // 更新血量条显示
    if (bUseDebugHealthBar)
    {
        // 使用Debug血量条（开发调试用）
        DrawHealthBar();
    }
    else
    {
        // 使用UMG Widget血量条
        UpdateHealthBar();
    }
}

void ABaseEnemy::DrawHealthBar()
{
    if (CurrentState == EEnemyState::Dead)
    {
        return;
    }
    
    // 计算血量百分比
    float HealthPercent = (Stats.MaxHealth > 0.0f) ? (CurrentHealth / Stats.MaxHealth) : 0.0f;
    HealthPercent = FMath::Clamp(HealthPercent, 0.0f, 1.0f);
    
    // 血量条位置和大小
    FVector BarLocation = GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);  // 在头顶上方
    FVector BarSize = FVector(50.0f, 8.0f, 2.0f);  // 宽度50，高度8，厚度2
    
    // 绘制背景（灰色）
    FVector BackgroundStart = BarLocation - FVector(BarSize.X * 0.5f, 0.0f, 0.0f);
    FVector BackgroundEnd = BarLocation + FVector(BarSize.X * 0.5f, 0.0f, 0.0f);
    DrawDebugLine(GetWorld(), BackgroundStart, BackgroundEnd, FColor(128, 128, 128), false, -1.0f, 0, 4.0f);
    
    // 绘制血量（绿色/红色）
    FVector HealthEnd = BarLocation - FVector(BarSize.X * 0.5f, 0.0f, 0.0f) + FVector(BarSize.X * HealthPercent, 0.0f, 0.0f);
    FColor HealthColor = (HealthPercent > 0.3f) ? FColor::Green : FColor::Red;
    DrawDebugLine(GetWorld(), BackgroundStart, HealthEnd, HealthColor, false, -1.0f, 0, 4.0f);
    
    // 绘制边框
    FVector TopLeft = BarLocation - FVector(BarSize.X * 0.5f, BarSize.Y * 0.5f, 0.0f);
    FVector TopRight = BarLocation + FVector(BarSize.X * 0.5f, -BarSize.Y * 0.5f, 0.0f);
    FVector BottomLeft = BarLocation + FVector(-BarSize.X * 0.5f, BarSize.Y * 0.5f, 0.0f);
    FVector BottomRight = BarLocation + FVector(BarSize.X * 0.5f, BarSize.Y * 0.5f, 0.0f);
    
    DrawDebugLine(GetWorld(), TopLeft, TopRight, FColor::White, false, -1.0f, 0, 1.0f);
    DrawDebugLine(GetWorld(), TopRight, BottomRight, FColor::White, false, -1.0f, 0, 1.0f);
    DrawDebugLine(GetWorld(), BottomRight, BottomLeft, FColor::White, false, -1.0f, 0, 1.0f);
    DrawDebugLine(GetWorld(), BottomLeft, TopLeft, FColor::White, false, -1.0f, 0, 1.0f);
}

void ABaseEnemy::UpdateHealthBar()
{
    if (!HealthBarWidget || !bShowHealthBar)
    {
        return;
    }
    
    // 如果死亡，隐藏血量条
    if (CurrentState == EEnemyState::Dead)
    {
        HealthBarWidget->SetVisibility(false);
        return;
    }
    
    // 获取Widget并更新
    UUserWidget* UserWidget = HealthBarWidget->GetUserWidgetObject();
    if (UserWidget)
    {
        // 尝试转换为EnemyHealthWidget
        class UEnemyHealthWidget* EnemyHealthWidget = Cast<UEnemyHealthWidget>(UserWidget);
        if (EnemyHealthWidget)
        {
            float HealthPercent = (Stats.MaxHealth > 0.0f) ? (CurrentHealth / Stats.MaxHealth) : 0.0f;
            EnemyHealthWidget->SetHealthPercent(HealthPercent);
            EnemyHealthWidget->SetHealthText(CurrentHealth, Stats.MaxHealth);
        }
    }
}

float ABaseEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (CurrentState == EEnemyState::Dead)
    {
        return 0.0f;
    }

    float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

    CurrentHealth -= ActualDamage;

    // 更新血量条显示
    UpdateHealthBar();

    PlayHitEffects();
    FlashMesh();

    OnTakeDamage.Broadcast();

    if (CurrentHealth <= 0.0f)
    {
        Die();
    }

    return ActualDamage;
}

void ABaseEnemy::Die()
{
    if (CurrentState == EEnemyState::Dead)
    {
        return;
    }

    UE_LOG(LogTemp, Error, TEXT("Enemy %s DIED! Location: %s"), *GetName(), *GetActorLocation().ToString());

    SetState(EEnemyState::Dead);

    // 触发敌人死亡事件
    if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(this))
    {
        FAdventureEventData EventData;
        EventData.EventType = EAdventureEventType::EnemyKilled;
        EventData.Description = FString::Printf(TEXT("Enemy %s killed"), *GetName());
        EventData.Target = this;
        EventBus->TriggerEvent(EventData);
    }

    PlayDeathEffects();

    OnDeath.Broadcast();

    GetCharacterMovement()->DisableMovement();

    if (GetCapsuleComponent())
    {
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (GetMesh())
    {
        GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
        GetMesh()->SetSimulatePhysics(true);
    }

    SetLifeSpan(5.0f);
    UE_LOG(LogTemp, Warning, TEXT("Enemy %s will be destroyed in 5 seconds"), *GetName());
}

void ABaseEnemy::Stun(float Duration)
{
    if (CurrentState == EEnemyState::Dead || CurrentState == EEnemyState::Stunned)
    {
        return;
    }

    SetState(EEnemyState::Stunned);
    StunTimer = Duration;

    GetCharacterMovement()->StopMovementImmediately();
}

void ABaseEnemy::SetState(EEnemyState NewState)
{
    if (CurrentState == NewState)
    {
        return;
    }

    EEnemyState OldState = CurrentState;
    CurrentState = NewState;

    OnStateChanged(OldState, NewState);
}

void ABaseEnemy::UpdateAI(float DeltaTime)
{
    // 如果由EnemyAIController控制，禁用自带的简单AI逻辑
    // EnemyAIController会处理视野检测、转向等复杂逻辑
    AEnemyAIController* EnemyAIController = Cast<AEnemyAIController>(GetController());
    if (EnemyAIController)
    {
        // EnemyAIController正在控制，不执行自带AI
        // 只处理攻击逻辑
        if (CurrentState == EEnemyState::Attack && AttackCooldownTimer <= 0.0f)
        {
            PerformAttack();
            AttackCooldownTimer = Stats.AttackCooldown;
        }
        return;
    }

    // 以下是没有EnemyAIController时的备用简单AI逻辑
    switch (CurrentState)
    {
    case EEnemyState::Idle:
        if (PatrolPoints.Num() > 0)
        {
            SetState(EEnemyState::Patrol);
        }
        else if (IsPlayerInRange(Stats.DetectionRange))
        {
            SetState(EEnemyState::Chase);
        }
        break;

    case EEnemyState::Patrol:
        if (IsPlayerInRange(Stats.DetectionRange))
        {
            SetState(EEnemyState::Chase);
        }
        else
        {
            MoveToNextPatrolPoint();
        }
        break;

    case EEnemyState::Chase:
        if (!IsPlayerInRange(Stats.DetectionRange))
        {
            SetState(EEnemyState::Idle);
        }
        else if (IsPlayerInRange(Stats.AttackRange) && AttackCooldownTimer <= 0.0f)
        {
            SetState(EEnemyState::Attack);
        }
        else
        {
            AActor* Player = GetTargetPlayer();
            if (Player)
            {
                FVector Direction = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal();
                AddMovementInput(Direction);
            }
        }
        break;

    case EEnemyState::Attack:
        if (AttackCooldownTimer <= 0.0f)
        {
            PerformAttack();
            AttackCooldownTimer = Stats.AttackCooldown;
        }

        if (!IsPlayerInRange(Stats.AttackRange))
        {
            SetState(EEnemyState::Chase);
        }
        break;

    default:
        break;
    }
}

AActor* ABaseEnemy::GetTargetPlayer() const
{
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        return PlayerController->GetPawn();
    }
    return nullptr;
}

bool ABaseEnemy::IsPlayerInRange(float Range) const
{
    AActor* Player = GetTargetPlayer();
    if (Player)
    {
        return FVector::Dist(GetActorLocation(), Player->GetActorLocation()) <= Range;
    }
    return false;
}

void ABaseEnemy::MoveToNextPatrolPoint()
{
    if (PatrolPoints.Num() == 0)
    {
        return;
    }

    AActor* TargetPoint = PatrolPoints[CurrentPatrolIndex];
    if (TargetPoint)
    {
        FVector Direction = (TargetPoint->GetActorLocation() - GetActorLocation()).GetSafeNormal();
        AddMovementInput(Direction);

        if (FVector::Dist(GetActorLocation(), TargetPoint->GetActorLocation()) < 100.0f)
        {
            CurrentPatrolIndex = (CurrentPatrolIndex + 1) % PatrolPoints.Num();
        }
    }
}

void ABaseEnemy::OnStateChanged(EEnemyState OldState, EEnemyState NewState)
{
}

void ABaseEnemy::PerformAttack()
{
    AActor* Player = GetTargetPlayer();
    if (Player && IsPlayerInRange(Stats.AttackRange))
    {
        // 对玩家造成伤害
        AAdventureCharacter* PlayerCharacter = Cast<AAdventureCharacter>(Player);
        if (PlayerCharacter)
        {
            UGameplayStatics::ApplyDamage(PlayerCharacter, Stats.AttackDamage, GetController(), this, nullptr);
        }
    }
}

void ABaseEnemy::CheckVoidFall()
{
    if (CurrentState == EEnemyState::Dead)
    {
        return;
    }

    float CurrentZ = GetActorLocation().Z;
    if (CurrentZ < VoidThreshold)
    {
        UE_LOG(LogTemp, Error, TEXT("Enemy %s fell into void! Z=%.1f, Threshold=%.1f, Location=%s"), 
            *GetName(), CurrentZ, VoidThreshold, *GetActorLocation().ToString());
        Die();
    }
}

void ABaseEnemy::OnCapsuleOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor || OtherActor == this)
    {
        return;
    }

    // 如果碰到玩家，造成伤害
    AAdventureCharacter* PlayerCharacter = Cast<AAdventureCharacter>(OtherActor);
    if (PlayerCharacter && CurrentState != EEnemyState::Dead)
    {
        UE_LOG(LogTemp, Warning, TEXT("Enemy %s touched player, dealing %.1f damage"), *GetName(), Stats.AttackDamage);
        UGameplayStatics::ApplyDamage(PlayerCharacter, Stats.AttackDamage, GetController(), this, nullptr);
    }
}

void ABaseEnemy::OnStunEnded()
{
    SetState(EEnemyState::Idle);
}

void ABaseEnemy::PlayHitEffects()
{
    if (HitSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), HitSound, GetActorLocation());
    }

    if (HitEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), HitEffect, GetActorTransform());
    }
}

void ABaseEnemy::PlayDeathEffects()
{
    if (DeathSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DeathSound, GetActorLocation());
    }

    if (DeathEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DeathEffect, GetActorTransform());
    }
}

void ABaseEnemy::FlashMesh()
{
    if (HitFlashMaterial && GetMesh())
    {
        int32 MaterialCount = GetMesh()->GetNumMaterials();
        for (int32 i = 0; i < MaterialCount; ++i)
        {
            GetMesh()->SetMaterial(i, HitFlashMaterial);
        }

        GetWorldTimerManager().SetTimer(HitFlashTimerHandle, this, &ABaseEnemy::RestoreOriginalMaterials, 0.1f, false);
    }
}

void ABaseEnemy::RestoreOriginalMaterials()
{
    if (GetMesh() && OriginalMaterials.Num() > 0)
    {
        for (int32 i = 0; i < OriginalMaterials.Num() && i < GetMesh()->GetNumMaterials(); ++i)
        {
            GetMesh()->SetMaterial(i, OriginalMaterials[i]);
        }
    }
}
