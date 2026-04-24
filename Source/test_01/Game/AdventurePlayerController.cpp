// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventurePlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "../Characters/AdventureCharacter.h"
#include "../Interactables/BaseInteractable.h"
#include "../Events/AdventureEventBus.h"
#include "../Utils/AdventureLog.h"
#include "Kismet/KismetSystemLibrary.h"

AAdventurePlayerController::AAdventurePlayerController()
{
    CurrentInputMode = EInputMode::Game;
}

void AAdventurePlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
    {
        Subsystem->AddMappingContext(DefaultMappingContext, 0);
    }

    SetInputModeGame();
}

void AAdventurePlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 降低检测频率以优化性能
    InteractionCheckTimer += DeltaTime;
    if (InteractionCheckTimer >= InteractionCheckInterval)
    {
        InteractionCheckTimer = 0.0f;
        CheckForInteractables();
    }
}

void AAdventurePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
    {
        EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AAdventurePlayerController::OnInteractPressed);
        EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &AAdventurePlayerController::OnPausePressed);
    }
}

void AAdventurePlayerController::SetInputModeGame()
{
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    bShowMouseCursor = false;
    CurrentInputMode = EInputMode::Game;
}

void AAdventurePlayerController::SetInputModeUI()
{
    FInputModeUIOnly InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(InputMode);
    bShowMouseCursor = true;
    CurrentInputMode = EInputMode::UI;
}

void AAdventurePlayerController::SetInputModeGameAndUI()
{
    FInputModeGameAndUI InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(InputMode);
    bShowMouseCursor = true;
    CurrentInputMode = EInputMode::GameAndUI;
}

void AAdventurePlayerController::CheckForInteractables()
{
    APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn)
    {
        return;
    }

    // 确定检测起点和方向
    FVector TraceStart;
    FVector TraceDirection;
    
    if (bUseCameraDirection && PlayerCameraManager)
    {
        // 使用摄像机方向和位置
        TraceStart = PlayerCameraManager->GetCameraLocation();
        TraceDirection = PlayerCameraManager->GetCameraRotation().Vector();
    }
    else
    {
        // 使用角色位置和朝向
        FVector CharacterLocation = ControlledPawn->GetActorLocation();
        TraceStart = CharacterLocation + FVector(0, 0, 50); // 角色中心高度
        TraceDirection = ControlledPawn->GetActorRotation().Vector();
    }
    
    FVector TraceEnd = TraceStart + (TraceDirection * InteractionCheckDistance);

    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(GetPawn());

    bool bHit = false;
    ABaseInteractable* BestInteractable = nullptr;
    float BestDistance = InteractionCheckDistance;
    
    if (bUseSphereSweep)
    {
        // 使用球体扫掠 + 多射线检测组合方案
        // 首先进行球体扫掠找到潜在目标
        bHit = GetWorld()->SweepSingleByChannel(HitResult, TraceStart, TraceEnd, FQuat::Identity,
            ECC_Visibility, FCollisionShape::MakeSphere(InteractionCheckRadius), QueryParams);
        
        if (bHit)
        {
            BestInteractable = Cast<ABaseInteractable>(HitResult.GetActor());
        }
        
        // 如果球体扫掠没找到可交互物体，尝试多条射线检测
        if (!BestInteractable)
        {
            // 中心射线
            FHitResult CenterHit;
            if (GetWorld()->LineTraceSingleByChannel(CenterHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
            {
                ABaseInteractable* Interactable = Cast<ABaseInteractable>(CenterHit.GetActor());
                if (Interactable && Interactable->CanInteract(GetPawn()))
                {
                    float Dist = FVector::Dist(TraceStart, CenterHit.ImpactPoint);
                    if (Dist < BestDistance)
                    {
                        BestDistance = Dist;
                        BestInteractable = Interactable;
                        bHit = true;
                    }
                }
            }
            
            // 如果中心射线没找到，尝试偏移射线（十字形）
            if (!BestInteractable)
            {
                FVector Right = FVector::CrossProduct(TraceDirection, FVector::UpVector).GetSafeNormal();
                FVector Up = FVector::CrossProduct(Right, TraceDirection).GetSafeNormal();
                
                // 水平和垂直偏移
                float OffsetAmount = InteractionCheckRadius * 0.5f;
                FVector Offsets[4] = {
                    Right * OffsetAmount,
                    -Right * OffsetAmount,
                    Up * OffsetAmount,
                    -Up * OffsetAmount
                };
                
                for (int32 i = 0; i < 4; i++)
                {
                    FVector OffsetStart = TraceStart + Offsets[i];
                    FVector OffsetEnd = TraceEnd + Offsets[i];
                    
                    FHitResult OffsetHit;
                    if (GetWorld()->LineTraceSingleByChannel(OffsetHit, OffsetStart, OffsetEnd, ECC_Visibility, QueryParams))
                    {
                        ABaseInteractable* Interactable = Cast<ABaseInteractable>(OffsetHit.GetActor());
                        if (Interactable && Interactable->CanInteract(GetPawn()))
                        {
                            float Dist = FVector::Dist(TraceStart, OffsetHit.ImpactPoint);
                            if (Dist < BestDistance)
                            {
                                BestDistance = Dist;
                                BestInteractable = Interactable;
                                bHit = true;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        // 使用传统射线检测
        bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
        if (bHit)
        {
            BestInteractable = Cast<ABaseInteractable>(HitResult.GetActor());
        }
    }

    // 调试绘制
    if (GetWorld())
    {
        FColor LineColor = bHit ? FColor::Green : FColor::Red;
        float DebugDuration = 0.0f;
        
        // 绘制中心射线
        FAdventureLog::DrawDebugLine(GetWorld(), TraceStart, TraceEnd, LineColor, DebugDuration);
        
        if (bUseSphereSweep)
        {
            // 绘制球体扫掠范围
            FAdventureLog::DrawDebugSphere(GetWorld(), TraceStart, InteractionCheckRadius, FColor::Blue, DebugDuration);
            FAdventureLog::DrawDebugSphere(GetWorld(), TraceEnd, InteractionCheckRadius, LineColor, DebugDuration);
        }
        
        if (bHit && BestInteractable)
        {
            FAdventureLog::DrawDebugSphere(GetWorld(), BestInteractable->GetActorLocation(), 20.0f, FColor::Yellow, DebugDuration);
        }
    }

    if (bHit && BestInteractable)
    {
        ABaseInteractable* Interactable = BestInteractable;
        if (Interactable)
        {
            ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Debug, FString::Printf(TEXT("CheckForInteractables: Found interactable %s"), *Interactable->GetName()));
            
            if (Interactable->CanInteract(GetPawn()))
            {
                // 检测是否被遮挡
                bool bIsOccluded = false;
                if (bCheckOcclusion)
                {
                    FHitResult OcclusionHit;
                    FCollisionQueryParams OcclusionParams;
                    OcclusionParams.AddIgnoredActor(GetPawn());
                    OcclusionParams.AddIgnoredActor(Interactable);
                    
                    // 从玩家到物体中心进行射线检测
                    FVector InteractableLocation = Interactable->GetActorLocation();
                    if (GetWorld()->LineTraceSingleByChannel(OcclusionHit, TraceStart, InteractableLocation, ECC_Visibility, OcclusionParams))
                    {
                        bIsOccluded = true;
                        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Debug, TEXT("CheckForInteractables: Interactable is occluded"));
                    }
                }
                
                if (!bIsOccluded && CurrentFocusedInteractable != Interactable)
                {
                    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, FString::Printf(TEXT("CheckForInteractables: Now focusing on %s"), *Interactable->GetName()));
                    OnLoseFocusInteractable();
                    CurrentFocusedInteractable = Interactable;
                    OnFocusInteractable(Interactable);
                }
            }
            else
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Debug, TEXT("CheckForInteractables: Interactable CanInteract returned false"));
                if (CurrentFocusedInteractable)
                {
                    OnLoseFocusInteractable();
                }
            }
        }
        else
        {
            if (CurrentFocusedInteractable)
            {
                OnLoseFocusInteractable();
            }
        }
    }
    else
    {
        if (CurrentFocusedInteractable)
        {
            OnLoseFocusInteractable();
        }
    }
}

void AAdventurePlayerController::Interact()
{
    if (CurrentFocusedInteractable)
    {
        CurrentFocusedInteractable->Interact(GetPawn());
    }
}

AAdventureCharacter* AAdventurePlayerController::GetAdventureCharacter() const
{
    return Cast<AAdventureCharacter>(GetPawn());
}

void AAdventurePlayerController::OnInteractPressed()
{
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("OnInteractPressed: E key pressed"));
    
    if (CurrentFocusedInteractable)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, FString::Printf(TEXT("OnInteractPressed: Interacting with %s"), *CurrentFocusedInteractable->GetName()));
        Interact();
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("OnInteractPressed: No interactable in focus"));
    }
}

void AAdventurePlayerController::OnPausePressed()
{
    OnPauseRequested.Broadcast();
}

void AAdventurePlayerController::OnFocusInteractable(ABaseInteractable* Interactable)
{
    if (Interactable)
    {
        Interactable->OnBeginFocus(GetPawn());
        
        // 显示可交互提示通知
        if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(GetWorld()))
        {
            EventBus->ShowNotification(FText::FromString(TEXT("按 [E] 进行交互")), 2.0f);
        }
    }
    OnInteractableFocused.Broadcast(Interactable);
}

void AAdventurePlayerController::OnLoseFocusInteractable()
{
    if (CurrentFocusedInteractable)
    {
        CurrentFocusedInteractable->OnEndFocus(GetPawn());
    }
    CurrentFocusedInteractable = nullptr;
    OnInteractableLostFocus.Broadcast();
}
