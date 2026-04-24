// Copyright Epic Games, Inc. All Rights Reserved.

#include "Refrigerator.h"
#include "Components/SceneComponent.h"
#include "../Characters/AdventureCharacter.h"
#include "../Components/AdsorptionComponent.h"
#include "../Utils/AdventureLog.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "../Events/AdventureEventBus.h"

ARefrigerator::ARefrigerator()
{
    InteractableType = EInteractableType::Refrigerator;

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    DoorMesh->SetupAttachment(BaseMesh);

    AdsorptionPoint = CreateDefaultSubobject<USceneComponent>(TEXT("AdsorptionPoint"));
    AdsorptionPoint->SetupAttachment(RootComponent);
    AdsorptionPoint->SetRelativeLocation(AdsorptionOffset);
    AdsorptionPoint->SetRelativeRotation(AdsorptionRotation);
}

void ARefrigerator::BeginPlay()
{
    Super::BeginPlay();

    UpdateVisualState();
}

void ARefrigerator::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsOnCooldown && CooldownTimer > 0.0f)
    {
        CooldownTimer -= DeltaTime;
        if (CooldownTimer <= 0.0f)
        {
            OnCooldownComplete();
        }
    }
}

bool ARefrigerator::CanInteract(AActor* InteractingActor) const
{
    ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Debug, TEXT("CanInteract check started"), const_cast<ARefrigerator*>(this));
    
    if (!Super::CanInteract(InteractingActor))
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("CanInteract: Base check failed"));
        return false;
    }

    if (!bIsActive)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("CanInteract: Refrigerator is not active"));
        return false;
    }

    if (bIsOnCooldown)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("CanInteract: Refrigerator is on cooldown"));
        return false;
    }

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(InteractingActor);
    if (!Character)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("CanInteract: Interacting actor is not AdventureCharacter"));
        return false;
    }

    ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("CanInteract: SUCCESS - Can interact with refrigerator"), const_cast<ARefrigerator*>(this));
    return true;
}

void ARefrigerator::Interact(AActor* InteractingActor)
{
    ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("Interact called"), this);
    
    Super::Interact(InteractingActor);

    AAdventureCharacter* Character = Cast<AAdventureCharacter>(InteractingActor);
    if (Character)
    {
        ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("Interact: Character valid, starting adsorption"), Character);
        StartAdsorption(Character);
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("Interact: Failed to cast to AdventureCharacter"));
    }
}

bool ARefrigerator::CanBeAdsorbed() const
{
    return bCanBeAdsorbed && bIsActive && !bIsOnCooldown;
}

void ARefrigerator::StartAdsorption(AAdventureCharacter* Character)
{
    ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("StartAdsorption called"), this);
    
    if (!CanBeAdsorbed())
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("StartAdsorption: CanBeAdsorbed returned false"));
        return;
    }

    if (!Character)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("StartAdsorption: Character is NULL"));
        return;
    }

    PendingCharacter = Character;
    ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("StartAdsorption: PendingCharacter set"), Character);

    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Opening door..."));
    OpenDoor();

    if (TransformationAura)
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Spawning transformation aura"));
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), TransformationAura, GetActorTransform());
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("StartAdsorption: TransformationAura is NULL"));
    }

    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Broadcasting OnAdsorptionRequested"));
    OnAdsorptionRequested.Broadcast(Character);

    // 触发交互开始事件
    if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(this))
    {
        FAdventureEventData EventData;
        EventData.EventType = EAdventureEventType::InteractionStarted;
        EventData.Description = TEXT("Transformation Started!");
        EventData.Instigator = Character;
        EventData.Target = this;
        EventBus->TriggerEvent(EventData);

    }

    if (Character->GetAdsorptionComp())
    {
        ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Calling AdsorptionComponent.StartAdsorption"), Character);
        Character->GetAdsorptionComp()->StartAdsorption(this);
    }
    else
    {
        ADVENTURE_LOG_INTERACT_CONTEXT(EAdventureLogLevel::Error, TEXT("StartAdsorption: Character has no AdsorptionComponent!"), Character);
    }

    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("StartAdsorption: Starting cooldown"));
    StartCooldown();
}

void ARefrigerator::CompleteAdsorption()
{
    CloseDoor();
    PendingCharacter = nullptr;
}

void ARefrigerator::SetActive(bool bNewActive)
{
    bIsActive = bNewActive;
    UpdateVisualState();
}

FTransform ARefrigerator::GetAdsorptionTransform() const
{
    if (AdsorptionPoint)
    {
        return AdsorptionPoint->GetComponentTransform();
    }

    FTransform Transform;
    Transform.SetLocation(GetActorLocation() + GetActorForwardVector() * AdsorptionOffset.X);
    Transform.SetRotation(GetActorRotation().Quaternion());
    return Transform;
}

void ARefrigerator::OpenDoor()
{
    if (DoorOpenSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DoorOpenSound, GetActorLocation());
    }

    if (DoorMesh)
    {
        FRotator CurrentRotation = DoorMesh->GetRelativeRotation();
        FRotator TargetRotation = CurrentRotation + FRotator(0.0f, 120.0f, 0.0f);
        DoorMesh->SetRelativeRotation(TargetRotation);
    }
}

void ARefrigerator::CloseDoor()
{
    if (DoorCloseSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DoorCloseSound, GetActorLocation());
    }

    if (DoorMesh)
    {
        FRotator CurrentRotation = DoorMesh->GetRelativeRotation();
        FRotator TargetRotation = CurrentRotation - FRotator(0.0f, 120.0f, 0.0f);
        DoorMesh->SetRelativeRotation(TargetRotation);
    }
}

void ARefrigerator::OnCooldownComplete()
{
    bIsOnCooldown = false;
    CooldownTimer = 0.0f;
    UpdateVisualState();
}

void ARefrigerator::UpdateVisualState()
{
    ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, FString::Printf(TEXT("UpdateVisualState: bIsActive=%s, bIsOnCooldown=%s"), 
        bIsActive ? TEXT("true") : TEXT("false"), 
        bIsOnCooldown ? TEXT("true") : TEXT("false")));
    
    if (BaseMesh)
    {
        if (bIsActive && !bIsOnCooldown)
        {
            if (ActiveMaterial)
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("UpdateVisualState: Setting ActiveMaterial"));
                BaseMesh->SetMaterial(0, ActiveMaterial);
            }
            else
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("UpdateVisualState: ActiveMaterial is NULL"));
            }
        }
        else
        {
            if (InactiveMaterial)
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Info, TEXT("UpdateVisualState: Setting InactiveMaterial"));
                BaseMesh->SetMaterial(0, InactiveMaterial);
            }
            else
            {
                ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Warning, TEXT("UpdateVisualState: InactiveMaterial is NULL"));
            }
        }
    }
    else
    {
        ADVENTURE_LOG_INTERACT(EAdventureLogLevel::Error, TEXT("UpdateVisualState: BaseMesh is NULL"));
    }
}

void ARefrigerator::StartCooldown()
{
    // 冰箱是一次性的，不需要冷却，直接设置为不可用
    bIsOnCooldown = true;
    UpdateVisualState();
}

void ARefrigerator::ApplyHighlight()
{
    // 使用发光材质而不是默认的高亮材质
    if (GlowMaterial && BaseMesh)
    {
        BaseMesh->SetMaterial(0, GlowMaterial);
    }
    else
    {
        // 如果没有设置发光材质，使用父类的高亮逻辑
        Super::ApplyHighlight();
    }
}

void ARefrigerator::RemoveHighlight()
{
    // 不再恢复原始材质，而是根据当前状态更新视觉
    UpdateVisualState();
}
