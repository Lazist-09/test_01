// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdsorptionComponent.h"
#include "../Characters/AdventureCharacter.h"
#include "../Interactables/Refrigerator.h"
#include "../Events/AdventureEventBus.h"
#include "../Utils/AdventureLog.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

UAdsorptionComponent::UAdsorptionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UAdsorptionComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UAdsorptionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bIsAdsorbing && CurrentTarget)
    {
        UpdateAdsorption(DeltaTime);
    }
}

void UAdsorptionComponent::StartAdsorption(ARefrigerator* Target)
{
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("AdsorptionComponent::StartAdsorption called"));
    
    if (!Target)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("StartAdsorption: Target is NULL"));
        return;
    }

    if (bIsAdsorbing)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("StartAdsorption: Already adsorbing"));
        return;
    }

    CurrentTarget = Target;
    bIsAdsorbing = true;
    AdsorptionProgress = 0.0f;
    AdsorptionTimer = 0.0f;

    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Adsorption started"));

    AActor* Owner = GetOwner();
    if (Owner)
    {
        StartPosition = Owner->GetActorLocation();
        StartRotation = Owner->GetActorRotation();

        FVector TargetLocation = CurrentTarget->GetActorLocation();
        FVector Direction = (StartPosition - TargetLocation).GetSafeNormal();
        TargetPosition = TargetLocation + Direction * Config.SurfaceOffset.X + Config.SurfaceOffset;

        FVector ToTarget = (TargetLocation - StartPosition).GetSafeNormal();
        TargetRotation = FRotationMatrix::MakeFromX(ToTarget).Rotator();

        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, FString::Printf(TEXT("StartAdsorption: StartPos=%s, TargetPos=%s"), 
            *StartPosition.ToString(), *TargetPosition.ToString()));

        AAdventureCharacter* Character = Cast<AAdventureCharacter>(Owner);
        if (Character && Character->GetCharacterMovement())
        {
            ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Disabling character movement"));
            Character->GetCharacterMovement()->DisableMovement();
        }
        else
        {
            ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("StartAdsorption: Failed to disable movement - Character or MovementComp is NULL"));
        }
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("StartAdsorption: Owner is NULL"));
    }

    OnAdsorptionStarted.Broadcast(CurrentTarget);
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: OnAdsorptionStarted broadcasted"));
}

void UAdsorptionComponent::CancelAdsorption()
{
    if (!bIsAdsorbing)
    {
        return;
    }

    bIsAdsorbing = false;
    CurrentTarget = nullptr;
    AdsorptionProgress = 0.0f;

    AActor* Owner = GetOwner();
    if (Owner)
    {
        AAdventureCharacter* Character = Cast<AAdventureCharacter>(Owner);
        if (Character && Character->GetCharacterMovement())
        {
            Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        }
    }

    OnAdsorptionCancelled.Broadcast();
}

void UAdsorptionComponent::UpdateAdsorption(float DeltaTime)
{
    if (!CurrentTarget || !GetOwner())
    {
        CancelAdsorption();
        return;
    }

    AdsorptionTimer += DeltaTime;

    if (AdsorptionTimer < Config.AdsorptionDelay)
    {
        return;
    }

    float ActualProgress = (AdsorptionTimer - Config.AdsorptionDelay) * (Config.AdsorptionSpeed / 1000.0f);
    AdsorptionProgress = FMath::Clamp(ActualProgress, 0.0f, 1.0f);

    // 只插值位置，保持角色直立
    FVector NewLocation = FMath::Lerp(StartPosition, TargetPosition, AdsorptionProgress);
    
    // 只改变水平朝向（Yaw），保持Pitch和Roll为0（直立）
    FRotator CurrentRot = GetOwner()->GetActorRotation();
    FRotator TargetHorizontalRot = TargetRotation;
    TargetHorizontalRot.Pitch = 0.0f;  // 保持直立，不俯仰
    TargetHorizontalRot.Roll = 0.0f;   // 保持直立，不翻滚
    
    FRotator NewRotation = FMath::Lerp(StartRotation, TargetHorizontalRot, AdsorptionProgress);
    NewRotation.Pitch = 0.0f;  // 强制保持直立
    NewRotation.Roll = 0.0f;

    GetOwner()->SetActorLocationAndRotation(NewLocation, NewRotation);

    float DistanceToTarget = FVector::Dist(GetOwner()->GetActorLocation(), TargetPosition);
    if (DistanceToTarget <= Config.SnapDistance || AdsorptionProgress >= 1.0f)
    {
        CompleteAdsorption();
    }
}

void UAdsorptionComponent::CompleteAdsorption()
{
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("AdsorptionComponent::CompleteAdsorption called"));
    
    SnapToSurface();

    bIsAdsorbing = false;

    AActor* Owner = GetOwner();
    if (Owner)
    {
        AAdventureCharacter* Character = Cast<AAdventureCharacter>(Owner);
        if (Character)
        {
            ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: Character found"), Character);
            
            if (Character->GetCharacterMovement())
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: Re-enabling movement"));
                Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            }

            // 显示技能解锁通知（无论是否自动变身都显示）
            if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(GetWorld()))
            {
                EventBus->ShowNotification(FText::FromString(TEXT("按 [Q] 进入/离开瞄准")), 2.0f);
            }
            
            if (bAutoTransformOnComplete)
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: Auto-transform enabled, calling TransformToSkillForm"));
                Character->TransformToSkillForm();
            }
            else
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: 技能已解锁，等待玩家按Q变身"));
            }
        }
        else
        {
            ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("CompleteAdsorption: Failed to cast Owner to AdventureCharacter"));
        }
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("CompleteAdsorption: Owner is NULL"));
    }

    OnAdsorptionCompleted.Broadcast();
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: OnAdsorptionCompleted broadcasted"));
    
    // 销毁冰箱（一次性使用）
    if (CurrentTarget)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("CompleteAdsorption: Destroying refrigerator"));
        CurrentTarget->Destroy();
    }
    
    CurrentTarget = nullptr;
}

void UAdsorptionComponent::SnapToSurface()
{
    if (GetOwner())
    {
        GetOwner()->SetActorLocation(TargetPosition);
        GetOwner()->SetActorRotation(TargetRotation);
    }
}

ARefrigerator* UAdsorptionComponent::FindNearestRefrigerator()
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return nullptr;
    }

    TArray<AActor*> FoundRefrigerators;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ARefrigerator::StaticClass(), FoundRefrigerators);

    ARefrigerator* Nearest = nullptr;
    float MinDistance = Config.DetectionRadius;

    for (AActor* Actor : FoundRefrigerators)
    {
        ARefrigerator* Refrigerator = Cast<ARefrigerator>(Actor);
        if (Refrigerator && Refrigerator->CanBeAdsorbed())
        {
            float Distance = FVector::Dist(Owner->GetActorLocation(), Refrigerator->GetActorLocation());
            if (Distance < MinDistance)
            {
                MinDistance = Distance;
                Nearest = Refrigerator;
            }
        }
    }

    return Nearest;
}
