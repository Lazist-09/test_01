// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ColaCanProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UParticleSystem;
class USoundBase;

USTRUCT(BlueprintType)
struct FColaCanConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float InitialSpeed = 2000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaxSpeed = 3000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Damage = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ExplosionRadius = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ExplosionForce = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float LifeSpan = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bExplodeOnImpact = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bApplyPhysicsImpulse = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TEnumAsByte<ECollisionChannel> CollisionChannel = ECC_GameTraceChannel1;
};

UCLASS()
class TEST_01_API AColaCanProjectile : public AActor
{
    GENERATED_BODY()

public:
    AColaCanProjectile();

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> CollisionSphere;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> CanMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
    FColaCanConfig Config;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* ExplosionEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* ExplosionSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* LaunchSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* TrailEffect;

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void FireInDirection(const FVector& ShootDirection);

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void Explode();

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void ApplyDamageAndPhysics();

protected:
    virtual void BeginPlay() override;

    UPROPERTY()
    FVector LaunchDirection;

    UPROPERTY()
    bool bHasExploded = false;

    UPROPERTY()
    UParticleSystemComponent* ActiveTrailEffect = nullptr;

    UFUNCTION()
    void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    void SpawnExplosionEffect();
    void PlayExplosionSound();
    void DestroyProjectile();
    
    // 物理碰撞检测（当使用物理模拟时）
    void CheckPhysicsCollision();

    UPROPERTY()
    float CurrentLifeTime = 0.0f;
    
    UPROPERTY()
    float StopTime = 0.0f;  // 记录停止时间
};
