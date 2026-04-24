// Copyright Epic Games, Inc. All Rights Reserved.

#include "GoalTrigger.h"
#include "../Game/AdventureGameMode.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

AGoalTrigger::AGoalTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
    TriggerBox->SetBoxExtent(FVector(100.0f, 100.0f, 100.0f));
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AGoalTrigger::OnOverlapBegin);
    TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AGoalTrigger::OnOverlapEnd);

    // 可选：添加视觉效果
    UStaticMeshComponent* MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    MeshComp->SetupAttachment(RootComponent);
    if (GoalMesh)
    {
        MeshComp->SetStaticMesh(GoalMesh);
    }
}

void AGoalTrigger::BeginPlay()
{
    Super::BeginPlay();
}

void AGoalTrigger::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    UE_LOG(LogTemp, Warning, TEXT("GoalTrigger: OnOverlapBegin called with %s"), OtherActor ? *OtherActor->GetName() : TEXT("NULL"));
    
    if (!OtherActor)
    {
        UE_LOG(LogTemp, Warning, TEXT("GoalTrigger: OtherActor is NULL"));
        return;
    }

    // 检查是否是玩家
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    UE_LOG(LogTemp, Warning, TEXT("GoalTrigger: PlayerPawn=%s, OtherActor=%s"), 
        PlayerPawn ? *PlayerPawn->GetName() : TEXT("NULL"), 
        *OtherActor->GetName());
    
    if (OtherActor == PlayerPawn)
    {
        UE_LOG(LogTemp, Log, TEXT("Player entered goal trigger!"));

        // 通知游戏模式
        AAdventureGameMode* GameMode = Cast<AAdventureGameMode>(UGameplayStatics::GetGameMode(GetWorld()));
        if (GameMode)
        {
            GameMode->OnPlayerReachedGoal();
            UE_LOG(LogTemp, Log, TEXT("GoalTrigger: Called OnPlayerReachedGoal"));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("GoalTrigger: GameMode is NULL!"));
        }

        // 播放效果
        if (GoalEffect)
        {
            UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), GoalEffect, GetActorLocation());
        }
        if (GoalSound)
        {
            UGameplayStatics::PlaySoundAtLocation(GetWorld(), GoalSound, GetActorLocation());
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("GoalTrigger: OtherActor is not player"));
    }
}

void AGoalTrigger::OnOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    if (!OtherActor)
    {
        return;
    }

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (OtherActor == PlayerPawn)
    {
        UE_LOG(LogTemp, Log, TEXT("Player left goal trigger!"));

        AAdventureGameMode* GameMode = Cast<AAdventureGameMode>(UGameplayStatics::GetGameMode(GetWorld()));
        if (GameMode)
        {
            GameMode->OnPlayerLeftGoal();
        }
    }
}