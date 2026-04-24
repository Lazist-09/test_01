// Copyright Epic Games, Inc. All Rights Reserved.

#include "EnemyAIController.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "../Characters/AdventureCharacter.h"
#include "../Enemies/BaseEnemy.h"

AEnemyAIController::AEnemyAIController(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;

    // 默认寻找玩家角色
    TargetClass = AAdventureCharacter::StaticClass();
}

void AEnemyAIController::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log, TEXT("EnemyAIController BeginPlay"));
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    ControlledEnemy = Cast<ABaseEnemy>(InPawn);

    if (ControlledEnemy)
    {
        UE_LOG(LogTemp, Log, TEXT("EnemyAIController possessed %s"), *ControlledEnemy->GetName());
        UE_LOG(LogTemp, Log, TEXT("  Enemy Location: %s"), *ControlledEnemy->GetActorLocation().ToString());
        UE_LOG(LogTemp, Log, TEXT("  Enemy IsValid: %s"), IsValid(ControlledEnemy) ? TEXT("Yes") : TEXT("No"));
        UE_LOG(LogTemp, Log, TEXT("  Enemy IsPendingKill: %s"), ControlledEnemy->IsPendingKillPending() ? TEXT("Yes") : TEXT("No"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("EnemyAIController possessed non-BaseEnemy pawn!"));
    }
}

void AEnemyAIController::OnUnPossess()
{
    Super::OnUnPossess();

    UE_LOG(LogTemp, Log, TEXT("EnemyAIController un-possessed"));

    ControlledEnemy = nullptr;
    CurrentTarget = nullptr;
}

void AEnemyAIController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!ControlledEnemy || ControlledEnemy->IsDead())
    {
        return;
    }

    // 每帧都更新移动（这样转向和移动才流畅）
    if (CurrentTarget)
    {
        UpdateMovement(DeltaTime);
        UpdateAttack();
    }

    // 定时更新AI逻辑（目标检测等）
    UpdateTimer += DeltaTime;
    if (UpdateTimer >= UpdateInterval)
    {
        UpdateTimer = 0.0f;
        UpdateAI(DeltaTime);
    }
}

void AEnemyAIController::UpdateAI(float DeltaTime)
{
    // 获取玩家
    AActor* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    
    // 检查当前目标是否仍然有效
    if (CurrentTarget)
    {
        // 检查目标是否有效
        if (CurrentTarget->IsPendingKillPending() || !CurrentTarget->IsValidLowLevel())
        {
            UE_LOG(LogTemp, Log, TEXT("Enemy lost target: invalid"));
            OnTargetLost();
            return;
        }
        
        // 检查目标是否还在视野内
        if (!IsTargetInVision())
        {
            UE_LOG(LogTemp, Log, TEXT("Enemy lost target: out of vision (angle: %.1f)"), 
                FMath::Acos(FVector::DotProduct(ControlledEnemy->GetActorForwardVector(), 
                (CurrentTarget->GetActorLocation() - ControlledEnemy->GetActorLocation()).GetSafeNormal())) * (180.0f / PI));
            OnTargetLost();
            return;
        }
        
        // 检查是否有视线
        if (bRequireLineOfSight && !HasLineOfSightToTarget())
        {
            UE_LOG(LogTemp, Log, TEXT("Enemy lost target: no line of sight"));
            OnTargetLost();
            return;
        }
        
        // 检查是否超出范围
        float Distance = FVector::Dist(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation());
        if (Distance > TargetSearchRadius)
        {
            UE_LOG(LogTemp, Log, TEXT("Enemy lost target: out of range (%.1f > %.1f)"), Distance, TargetSearchRadius);
            OnTargetLost();
            return;
        }
    }
    
    // 如果没有目标且允许自动搜索，则搜索目标
    if (!CurrentTarget && bAutoSearchTarget && Player)
    {
        SearchForTarget();
    }
    // 注意：移动和攻击在 Tick 中每帧更新，这里只处理目标检测
}

void AEnemyAIController::SearchForTarget()
{
    if (!ControlledEnemy)
    {
        return;
    }

    // 获取玩家角色作为目标
    AActor* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (Player)
    {
        float Distance = FVector::Dist(ControlledEnemy->GetActorLocation(), Player->GetActorLocation());

        // 检查距离
        if (Distance <= TargetSearchRadius)
        {
            // 检查视野（玩家是否在敌人前方）
            FVector ToPlayer = Player->GetActorLocation() - ControlledEnemy->GetActorLocation();
            ToPlayer.Z = 0.0f;
            ToPlayer.Normalize();

            FVector Forward = ControlledEnemy->GetActorForwardVector();
            Forward.Z = 0.0f;
            Forward.Normalize();

            float DotProduct = FVector::DotProduct(Forward, ToPlayer);
            float AngleDegrees = FMath::Acos(FMath::Clamp(DotProduct, -1.0f, 1.0f)) * (180.0f / PI);
            float HalfVisionAngle = VisionAngle * 0.5f;

            UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Distance=%.1f, Angle=%.1f, HalfVision=%.1f, Dot=%.2f"),
                Distance, AngleDegrees, HalfVisionAngle, DotProduct);

            if (AngleDegrees <= HalfVisionAngle)
            {
                // 在视野内，检查视线（使用Player而不是CurrentTarget，因为CurrentTarget还为NULL）
                bool bHasLineOfSight = true;
                if (bRequireLineOfSight)
                {
                    FVector Start = ControlledEnemy->GetActorLocation() + FVector(0, 0, 100.0f);
                    FVector End = Player->GetActorLocation() + FVector(0, 0, 100.0f);
                    
                    FHitResult HitResult;
                    FCollisionQueryParams QueryParams;
                    QueryParams.AddIgnoredActor(ControlledEnemy);
                    QueryParams.AddIgnoredActor(Player);
                    
                    bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams);
                    bHasLineOfSight = !bHit;
                    
                    UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Line of sight check - Hit=%s, Blocker=%s"),
                        bHit ? TEXT("Yes") : TEXT("No"),
                        bHit ? *HitResult.GetActor()->GetName() : TEXT("None"));
                }
                
                if (bHasLineOfSight)
                {
                    UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Target found!"));
                    SetCurrentTarget(Player);
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: No line of sight"));
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Out of vision angle"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Out of range (%.1f > %.1f)"), Distance, TargetSearchRadius);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SearchForTarget: Player not found"));
    }
}

void AEnemyAIController::OnTargetFound(AActor* FoundTarget)
{
    UE_LOG(LogTemp, Log, TEXT("EnemyAIController found target: %s"), *FoundTarget->GetName());
}

void AEnemyAIController::OnTargetLost()
{
    UE_LOG(LogTemp, Log, TEXT("EnemyAIController lost target"));
    ClearTarget();
}

void AEnemyAIController::UpdateMovement(float DeltaTime)
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        UE_LOG(LogTemp, Warning, TEXT("UpdateMovement: Early return - ControlledEnemy=%s, CurrentTarget=%s"),
            ControlledEnemy ? TEXT("Valid") : TEXT("NULL"),
            CurrentTarget ? TEXT("Valid") : TEXT("NULL"));
        return;
    }

    // 获取敌人状态
    EEnemyState State = ControlledEnemy->GetState();
    
    UE_LOG(LogTemp, Warning, TEXT("UpdateMovement: State=%d, Target=%s"), (int32)State, *CurrentTarget->GetName());

    // 只有在追击状态下才移动
    if (State == EEnemyState::Chase)
    {
        FVector TargetLocation = CurrentTarget->GetActorLocation();
        FVector CurrentLocation = ControlledEnemy->GetActorLocation();

        // 计算方向
        FVector Direction = (TargetLocation - CurrentLocation).GetSafeNormal();

        // 先转向目标
        FRotator TargetRotation = Direction.Rotation();
        TargetRotation.Pitch = 0.0f;
        TargetRotation.Roll = 0.0f;
        
        // 平滑转向（使用传入的DeltaTime，不要在这里使用GetWorld()->GetDeltaSeconds()）
        FRotator NewRotation = FMath::Lerp(ControlledEnemy->GetActorRotation(), TargetRotation, RotationSpeed * DeltaTime);
        ControlledEnemy->SetActorRotation(NewRotation);

        // 只有当面向目标时才移动（角度小于45度）
        float AngleToTarget = FVector::DotProduct(ControlledEnemy->GetActorForwardVector(), Direction);
        if (AngleToTarget > 0.7f)  // cos(45°) ≈ 0.7
        {
            // 检查前方是否会掉落虚空（射线检测地面）
            FVector CheckStart = CurrentLocation + Direction * 100.0f + FVector(0, 0, 100.0f);
            FVector CheckEnd = CheckStart - FVector(0, 0, 500.0f);
            
            FHitResult GroundHit;
            FCollisionQueryParams QueryParams;
            QueryParams.AddIgnoredActor(ControlledEnemy);
            
            bool bGroundFound = GetWorld()->LineTraceSingleByChannel(GroundHit, CheckStart, CheckEnd, ECC_WorldStatic, QueryParams);
            
            if (!bGroundFound || GroundHit.Location.Z < ControlledEnemy->GetVoidThreshold())
            {
                // 前方没有地面或地面在虚空以下，停止移动
                UE_LOG(LogTemp, Warning, TEXT("Enemy stopping: would fall into void"));
                return;
            }
            
            // 面向目标，可以移动
            ControlledEnemy->AddMovementInput(Direction, MovementSpeedScale);
            
            UE_LOG(LogTemp, Warning, TEXT("UpdateMovement: Moving towards target, SpeedScale=%.2f"), MovementSpeedScale);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("UpdateMovement: Not facing target yet, AngleToTarget=%.2f"), AngleToTarget);
        }
        // 如果角度太大，只转向不移动
    }
}

void AEnemyAIController::UpdateAttack()
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        return;
    }

    // 检查是否还在视野内
    if (!IsTargetInVision())
    {
        UE_LOG(LogTemp, Log, TEXT("Enemy lost target: out of vision"));
        OnTargetLost();
        return;
    }

    // 检查是否有视线（如果需要）
    if (bRequireLineOfSight && !HasLineOfSightToTarget())
    {
        UE_LOG(LogTemp, Log, TEXT("Enemy lost target: no line of sight"));
        OnTargetLost();
        return;
    }

    // 检查是否在攻击范围内
    if (IsTargetInRange(ControlledEnemy->Stats.AttackRange))
    {
        // 切换到攻击状态
        if (ControlledEnemy->GetState() != EEnemyState::Attack)
        {
            ControlledEnemy->SetState(EEnemyState::Attack);
        }
    }
    else if (IsTargetInRange(ControlledEnemy->Stats.DetectionRange))
    {
        // 在检测范围内但不在攻击范围内，切换到追击状态
        if (ControlledEnemy->GetState() != EEnemyState::Chase)
        {
            ControlledEnemy->SetState(EEnemyState::Chase);
        }
    }
    else
    {
        // 超出检测范围，失去目标
        UE_LOG(LogTemp, Log, TEXT("Enemy lost target: out of range"));
        OnTargetLost();
    }
}

ABaseEnemy* AEnemyAIController::GetControlledEnemy() const
{
    return ControlledEnemy;
}

bool AEnemyAIController::HasValidTarget() const
{
    return CurrentTarget != nullptr && !CurrentTarget->IsPendingKillPending();
}

void AEnemyAIController::SetCurrentTarget(AActor* NewTarget)
{
    if (NewTarget != CurrentTarget)
    {
        CurrentTarget = NewTarget;

        if (CurrentTarget)
        {
            OnTargetFound(CurrentTarget);
        }
    }
}

void AEnemyAIController::ClearTarget()
{
    if (CurrentTarget)
    {
        CurrentTarget = nullptr;

        if (ControlledEnemy)
        {
            ControlledEnemy->SetState(EEnemyState::Idle);
        }
    }
}

void AEnemyAIController::MoveToTarget(AActor* Target, float AcceptanceRadius)
{
    if (!Target)
    {
        return;
    }

    // 使用简单的移动请求
    MoveToActor(Target, AcceptanceRadius);
}

void AEnemyAIController::StopEnemyMovement()
{
    Super::StopMovement();
}

bool AEnemyAIController::IsTargetInRange(float Range) const
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        return false;
    }

    return FVector::Dist(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation()) <= Range;
}

float AEnemyAIController::GetDistanceToTarget() const
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        return -1.0f;
    }

    return FVector::Dist(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation());
}

bool AEnemyAIController::IsTargetInVision() const
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        return false;
    }

    FVector ToTarget = CurrentTarget->GetActorLocation() - ControlledEnemy->GetActorLocation();
    ToTarget.Z = 0.0f;  // 忽略高度差
    float DistanceToTarget = ToTarget.Size();
    ToTarget.Normalize();

    FVector Forward = ControlledEnemy->GetActorForwardVector();
    Forward.Z = 0.0f;
    Forward.Normalize();

    // 计算角度（点积）
    float DotProduct = FVector::DotProduct(Forward, ToTarget);
    float AngleDegrees = FMath::Acos(FMath::Clamp(DotProduct, -1.0f, 1.0f)) * (180.0f / PI);

    // 视野半角
    float HalfVisionAngle = VisionAngle * 0.5f;
    bool bInVision = AngleDegrees <= HalfVisionAngle;

    // 调试日志（当不在视野内时输出）
    if (!bInVision)
    {
        UE_LOG(LogTemp, Warning, TEXT("Vision Check: Enemy=%s, Target=%s, Dot=%.2f, Angle=%.1f, HalfVision=%.1f, InVision=%s"),
            *ControlledEnemy->GetName(),
            *CurrentTarget->GetName(),
            DotProduct,
            AngleDegrees,
            HalfVisionAngle,
            bInVision ? TEXT("Yes") : TEXT("No"));
    }

    return bInVision;
}

bool AEnemyAIController::HasLineOfSightToTarget() const
{
    if (!ControlledEnemy || !CurrentTarget)
    {
        return false;
    }

    FVector Start = ControlledEnemy->GetActorLocation() + FVector(0, 0, 100.0f);  // 从眼睛高度开始
    FVector End = CurrentTarget->GetActorLocation() + FVector(0, 0, 100.0f);

    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(ControlledEnemy);
    QueryParams.AddIgnoredActor(CurrentTarget);

    bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams);

    // 如果没有击中任何东西，说明有视线
    return !bHit;
}
