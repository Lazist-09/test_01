// Copyright Epic Games, Inc. All Rights Reserved.

#include "Checkpoint.h"
#include "../Characters/AdventureCharacter.h"
#include "../Events/AdventureEventBus.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

ACheckpoint::ACheckpoint()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
    TriggerBox->SetBoxExtent(FVector(50.0f, 50.0f, 100.0f));
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ACheckpoint::OnOverlapBegin);

    UStaticMeshComponent* MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    MeshComp->SetupAttachment(RootComponent);
    if (CheckpointMesh)
    {
        MeshComp->SetStaticMesh(CheckpointMesh);
    }
}

void ACheckpoint::BeginPlay()
{
    Super::BeginPlay();
}

void ACheckpoint::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor || bIsActive)
    {
        return;
    }

    AAdventureCharacter* PlayerCharacter = Cast<AAdventureCharacter>(OtherActor);
    if (PlayerCharacter)
    {
        ActivateCheckpoint();

        // 设置玩家的重生点
        PlayerCharacter->SetRespawnLocation(GetActorLocation());
        UE_LOG(LogTemp, Log, TEXT("Checkpoint activated at %s"), *GetActorLocation().ToString());
        
        // 显示重生点更新通知
        if (UAdventureEventBus* EventBus = UAdventureEventBus::Get(GetWorld()))
        {
            EventBus->ShowNotification(FText::FromString(TEXT("重生点已更新！")), 2.0f);
        }
    }
}

void ACheckpoint::ActivateCheckpoint()
{
    if (bIsActive)
    {
        return;
    }

    bIsActive = true;

    if (ActivateEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ActivateEffect, GetActorLocation());
    }
    if (ActivateSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), ActivateSound, GetActorLocation());
    }
}