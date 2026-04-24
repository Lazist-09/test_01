// Copyright Epic Games, Inc. All Rights Reserved.

#include "BaseInteractable.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "Kismet/GameplayStatics.h"

ABaseInteractable::ABaseInteractable()
{
    PrimaryActorTick.bCanEverTick = true;

    BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
    RootComponent = BaseMesh;

    InteractionTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionTrigger"));
    InteractionTrigger->SetupAttachment(RootComponent);
    InteractionTrigger->InitSphereRadius(InteractionRadius);
    InteractionTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    InteractionTrigger->SetGenerateOverlapEvents(true);
    InteractionTrigger->OnComponentBeginOverlap.AddDynamic(this, &ABaseInteractable::OnInteractionTriggerBeginOverlap);
    InteractionTrigger->OnComponentEndOverlap.AddDynamic(this, &ABaseInteractable::OnInteractionTriggerEndOverlap);

    InteractableType = EInteractableType::None;
}

void ABaseInteractable::BeginPlay()
{
    Super::BeginPlay();

    if (BaseMesh)
    {
        int32 MaterialCount = BaseMesh->GetNumMaterials();
        for (int32 i = 0; i < MaterialCount; ++i)
        {
            OriginalMaterials.Add(BaseMesh->GetMaterial(i));
        }
    }
}

void ABaseInteractable::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

bool ABaseInteractable::CanInteract(AActor* InteractingActor) const
{
    if (!bCanInteract)
    {
        return false;
    }

    if (InteractionData.bIsOneTimeUse && bHasBeenUsed)
    {
        return false;
    }

    // 距离检查由PlayerController的射线检测处理
    // 这里只检查基本状态
    return true;
}

void ABaseInteractable::Interact(AActor* InteractingActor)
{
    if (!CanInteract(InteractingActor))
    {
        return;
    }

    if (InteractionData.bIsOneTimeUse)
    {
        bHasBeenUsed = true;
    }

    PlayInteractionEffects();

    OnInteracted.Broadcast(InteractingActor);
}

void ABaseInteractable::OnBeginFocus(AActor* InteractingActor)
{
    if (bIsFocused)
    {
        return;
    }

    bIsFocused = true;
    ApplyHighlight();
    OnInteractionAvailable.Broadcast();
}

void ABaseInteractable::OnEndFocus(AActor* InteractingActor)
{
    if (!bIsFocused)
    {
        return;
    }

    bIsFocused = false;
    RemoveHighlight();
    OnInteractionUnavailable.Broadcast();
}

bool ABaseInteractable::IsInRange(AActor* InteractingActor) const
{
    if (!InteractingActor)
    {
        return false;
    }

    float Distance = FVector::Dist(GetActorLocation(), InteractingActor->GetActorLocation());
    return Distance <= InteractionRadius;
}

void ABaseInteractable::OnInteractionTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (OtherActor && OtherActor->IsA(APawn::StaticClass()))
    {
        OnBeginFocus(OtherActor);
    }
}

void ABaseInteractable::OnInteractionTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    if (OtherActor && OtherActor->IsA(APawn::StaticClass()))
    {
        OnEndFocus(OtherActor);
    }
}

void ABaseInteractable::ApplyHighlight()
{
    if (HighlightMaterial && BaseMesh)
    {
        int32 MaterialCount = BaseMesh->GetNumMaterials();
        for (int32 i = 0; i < MaterialCount; ++i)
        {
            BaseMesh->SetMaterial(i, HighlightMaterial);
        }
    }
}

void ABaseInteractable::RemoveHighlight()
{
    if (BaseMesh && OriginalMaterials.Num() > 0)
    {
        for (int32 i = 0; i < OriginalMaterials.Num(); ++i)
        {
            BaseMesh->SetMaterial(i, OriginalMaterials[i]);
        }
    }
}

void ABaseInteractable::PlayInteractionEffects()
{
    if (InteractionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), InteractionSound, GetActorLocation());
    }

    if (InteractionEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), InteractionEffect, GetActorTransform());
    }
}
