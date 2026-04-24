// Copyright Epic Games, Inc. All Rights Reserved.

#include "TargetDummy.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ATargetDummy::ATargetDummy(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    DummyConfig.DummyType = EDummyType::Basic;

    CurrentState = EEnemyState::Idle;
    
    // 不需要AI Controller
    AutoPossessAI = EAutoPossessAI::Disabled;
    
    // 确保有默认的Mesh
    if (GetMesh())
    {
        // 如果没有设置Mesh，使用一个默认的胶囊体作为视觉表示
        GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
    }
}

void ATargetDummy::BeginPlay()
{
    Super::BeginPlay();

    InitialHealth = Stats.MaxHealth * DummyConfig.HealthMultiplier;
    CurrentHealth = InitialHealth;
    InitialLocation = GetActorLocation();
    InitialRotation = GetActorRotation();

    if (IntactMesh && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(IntactMesh);
    }

    if (GetCharacterMovement())
    {
        GetCharacterMovement()->MaxWalkSpeed = 0.0f;
    }
}

void ATargetDummy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (DummyConfig.DummyType == EDummyType::Moving && CurrentState != EEnemyState::Dead)
    {
        float Time = GetWorld()->GetTimeSeconds();
        FVector NewLocation = InitialLocation + FVector(FMath::Sin(Time) * 200.0f, 0.0f, 0.0f);
        SetActorLocation(NewLocation);
    }
}

float ATargetDummy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (CurrentState == EEnemyState::Dead)
    {
        return 0.0f;
    }

    float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

    HitCount++;
    TotalDamageTaken += ActualDamage;

    if (DummyConfig.bShowDamageNumbers)
    {
        ShowDamageNumber(ActualDamage, GetActorLocation() + FVector(0, 0, 100));
    }

    OnDummyHit.Broadcast(ActualDamage, GetActorLocation());

    UpdateMeshByHealth();

    return ActualDamage;
}

void ATargetDummy::Die()
{
    if (CurrentState == EEnemyState::Dead)
    {
        return;
    }

    CurrentState = EEnemyState::Dead;

    PlayDeathEffects();

    OnDeath.Broadcast();

    if (DestroyedMesh && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(DestroyedMesh);
    }

    if (DummyConfig.bResetAfterTime)
    {
        StartResetTimer();
    }
}

void ATargetDummy::ResetDummy()
{
    GetWorldTimerManager().ClearTimer(ResetTimerHandle);

    OnDummyReset.Broadcast(HitCount);

    CurrentHealth = InitialHealth;
    CurrentState = EEnemyState::Idle;
    HitCount = 0;
    TotalDamageTaken = 0.0f;

    SetActorLocation(InitialLocation);
    SetActorRotation(InitialRotation);

    if (IntactMesh && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(IntactMesh);
    }

    if (GetCharacterMovement())
    {
        GetCharacterMovement()->StopMovementImmediately();
    }

    if (GetCapsuleComponent())
    {
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }

    if (GetMesh())
    {
        GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        GetMesh()->SetSimulatePhysics(false);
    }
}

void ATargetDummy::ShowDamageNumber(float Damage, const FVector& Location)
{
}

void ATargetDummy::SetDummyType(EDummyType NewType)
{
    DummyConfig.DummyType = NewType;

    switch (NewType)
    {
    case EDummyType::Basic:
        DummyConfig.HealthMultiplier = 1.0f;
        break;

    case EDummyType::Armored:
        DummyConfig.HealthMultiplier = 2.0f;
        break;

    case EDummyType::Explosive:
        DummyConfig.HealthMultiplier = 0.5f;
        break;

    case EDummyType::Moving:
        DummyConfig.HealthMultiplier = 1.0f;
        if (GetCharacterMovement())
        {
            GetCharacterMovement()->MaxWalkSpeed = 100.0f;
        }
        break;
    }

    InitialHealth = Stats.MaxHealth * DummyConfig.HealthMultiplier;
    CurrentHealth = InitialHealth;
}

void ATargetDummy::UpdateMeshByHealth()
{
    if (!GetMesh())
    {
        return;
    }

    float HealthPercent = CurrentHealth / InitialHealth;

    if (HealthPercent <= 0.0f && DestroyedMesh)
    {
        GetMesh()->SetSkeletalMesh(DestroyedMesh);
    }
    else if (HealthPercent <= 0.5f && DamagedMesh)
    {
        GetMesh()->SetSkeletalMesh(DamagedMesh);
    }
    else if (IntactMesh)
    {
        GetMesh()->SetSkeletalMesh(IntactMesh);
    }
}

void ATargetDummy::StartResetTimer()
{
    GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ATargetDummy::OnResetTimerComplete, DummyConfig.ResetTime, false);
}

void ATargetDummy::OnResetTimerComplete()
{
    ResetDummy();
}

void ATargetDummy::OnRep_HitCount()
{
}
