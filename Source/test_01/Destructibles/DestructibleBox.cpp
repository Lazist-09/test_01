// Copyright Epic Games, Inc. All Rights Reserved.

#include "DestructibleBox.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "../Destructibles/IDamageableObject.h"

ADestructibleBox::ADestructibleBox()
{
    PrimaryActorTick.bCanEverTick = true;

    BoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoxMesh"));
    RootComponent = BoxMesh;

    BoxMesh->SetSimulatePhysics(true);   // 启用物理模拟
    BoxMesh->SetEnableGravity(true);     // 启用重力
    BoxMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BoxMesh->SetCollisionObjectType(ECC_PhysicsBody);
    BoxMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    BoxMesh->SetMassOverrideInKg(NAME_None, Mass);
    
    // 设置不可移动（Static）但受重力影响
    BoxMesh->BodyInstance.bLockXTranslation = true;  // 锁定X轴移动
    BoxMesh->BodyInstance.bLockYTranslation = true;  // 锁定Y轴移动  
    BoxMesh->BodyInstance.bLockZTranslation = false; // 允许Z轴移动（重力方向）
    BoxMesh->BodyInstance.bLockXRotation = true;     // 锁定X轴旋转
    BoxMesh->BodyInstance.bLockYRotation = true;     // 锁定Y轴旋转
    BoxMesh->BodyInstance.bLockZRotation = true;     // 锁定Z轴旋转
    
    // 设置阻尼以增加稳定性
    BoxMesh->BodyInstance.LinearDamping = 0.1f;
    BoxMesh->BodyInstance.AngularDamping = 0.1f;

    CurrentHealth = BoxData.Health;
}

void ADestructibleBox::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = BoxData.Health;

    if (IntactMesh && BoxMesh)
    {
        BoxMesh->SetStaticMesh(IntactMesh);
    }
}

void ADestructibleBox::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ADestructibleBox::ApplyDamage(float Damage, AActor* DamageCauser, const FVector& HitLocation, const FVector& HitDirection)
{
    if (bIsDestroyed)
    {
        return;
    }

    CurrentHealth -= Damage;

    PlayHitEffects(HitLocation);

    if (CurrentHealth <= 0.0f)
    {
        DestroyBox(DamageCauser);
    }
    else
    {
        UpdateMeshState();

        if (bEnablePhysicsOnHit && BoxMesh && !BoxMesh->IsSimulatingPhysics())
        {
            EnablePhysics();
            LaunchBox(HitDirection, Damage * BoxData.PhysicsImpulseMultiplier);
        }
    }
}

void ADestructibleBox::DestroyBox(AActor* DestroyedBy)
{
    if (bIsDestroyed)
    {
        return;
    }

    bIsDestroyed = true;

    PlayDestroyEffects();

    if (BoxData.bSpawnDebris)
    {
        SpawnDebris();
    }

    switch (BoxData.DestructionType)
    {
    case EDestructionType::Destroy:
        Destroy();
        break;

    case EDestructionType::PhysicsLaunch:
        EnablePhysics();
        if (DestroyedBy)
        {
            FVector LaunchDir = (GetActorLocation() - DestroyedBy->GetActorLocation()).GetSafeNormal();
            LaunchBox(LaunchDir, 1000.0f * BoxData.PhysicsImpulseMultiplier);
        }
        SetLifeSpan(5.0f);
        break;

    case EDestructionType::BreakApart:
        Destroy();
        break;

    case EDestructionType::Explode:
        EnablePhysics();
        LaunchBox(FVector::UpVector, 2000.0f * BoxData.PhysicsImpulseMultiplier);
        SetLifeSpan(3.0f);
        break;
    }
}

void ADestructibleBox::LaunchBox(const FVector& LaunchDirection, float Force)
{
    if (BoxMesh && BoxMesh->IsSimulatingPhysics())
    {
        FVector Impulse = LaunchDirection.GetSafeNormal() * Force;
        BoxMesh->AddImpulse(Impulse, NAME_None, true);

        FVector RandomTorque = UKismetMathLibrary::RandomUnitVector() * Force * 0.5f;
        BoxMesh->AddTorqueInRadians(RandomTorque, NAME_None, true);
    }
}

void ADestructibleBox::SpawnDebris()
{
    if (!BoxData.DebrisClass)
    {
        return;
    }

    int32 DebrisCount = FMath::RandRange(BoxData.MinDebrisCount, BoxData.MaxDebrisCount);

    for (int32 i = 0; i < DebrisCount; ++i)
    {
        FVector SpawnLocation = GetActorLocation() + UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.0f, 50.0f);
        FRotator SpawnRotation = UKismetMathLibrary::RandomRotator(true);

        FActorSpawnParameters SpawnParams;
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

        AActor* Debris = GetWorld()->SpawnActor<AActor>(BoxData.DebrisClass, SpawnLocation, SpawnRotation, SpawnParams);

        if (Debris)
        {
            UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Debris->GetRootComponent());
            if (PrimComp && PrimComp->IsSimulatingPhysics())
            {
                FVector RandomDirection = UKismetMathLibrary::RandomUnitVector();
                float RandomForce = FMath::FRandRange(200.0f, 500.0f);
                PrimComp->AddImpulse(RandomDirection * RandomForce, NAME_None, true);
            }

            Debris->SetLifeSpan(3.0f);
        }
    }
}

void ADestructibleBox::UpdateMeshState()
{
    if (DamagedMesh && BoxMesh && CurrentHealth <= BoxData.Health * 0.5f)
    {
        BoxMesh->SetStaticMesh(DamagedMesh);
    }
}

void ADestructibleBox::PlayDestroyEffects()
{
    if (DestroySound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DestroySound, GetActorLocation());
    }

    if (DestroyEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DestroyEffect, GetActorTransform());
    }
}

void ADestructibleBox::PlayHitEffects(const FVector& Location)
{
    if (HitSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), HitSound, Location);
    }

    if (HitEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), HitEffect, FTransform(FRotator::ZeroRotator, Location));
    }
}

void ADestructibleBox::EnablePhysics()
{
    if (BoxMesh)
    {
        BoxMesh->SetSimulatePhysics(true);
        BoxMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    }
}

void ADestructibleBox::OnDestroyed_Implementation(AActor* DestroyedBy, float Damage)
{
    DestroyBox(DestroyedBy);
}

void ADestructibleBox::OnHitByProjectile_Implementation(AActor* Projectile, float Damage, const FHitResult& Hit)
{
    FVector HitDirection = Hit.ImpactNormal * -1.0f;
    ApplyDamage(Damage, Projectile, Hit.ImpactPoint, HitDirection);
}

bool ADestructibleBox::CanBeDestroyed_Implementation() const
{
    return !bIsDestroyed;
}

float ADestructibleBox::GetHealth_Implementation() const
{
    return CurrentHealth;
}

float ADestructibleBox::GetMaxHealth_Implementation() const
{
    return BoxData.Health;
}

void ADestructibleBox::TakeDamage_Implementation(float Damage, AActor* DamageCauser)
{
    FVector HitLocation = DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation();
    FVector HitDirection = (GetActorLocation() - HitLocation).GetSafeNormal();
    ApplyDamage(Damage, DamageCauser, HitLocation, HitDirection);
}
