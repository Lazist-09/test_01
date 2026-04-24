// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IDamageableObject.h"
#include "DestructibleBox.generated.h"

UENUM(BlueprintType)
enum class EDestructionType : uint8
{
    Destroy         UMETA(DisplayName = "销毁"),
    PhysicsLaunch   UMETA(DisplayName = "物理击飞"),
    BreakApart      UMETA(DisplayName = "碎裂"),
    Explode         UMETA(DisplayName = "爆炸")
};

USTRUCT(BlueprintType)
struct FDestructibleBoxData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Health = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EDestructionType DestructionType = EDestructionType::Destroy;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float PhysicsImpulseMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bSpawnDebris = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AActor> DebrisClass = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 MinDebrisCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 MaxDebrisCount = 6;
};

UCLASS()
class TEST_01_API ADestructibleBox : public AActor, public IIDamageableObject
{
    GENERATED_BODY()

public:
    ADestructibleBox();

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destructible")
    FDestructibleBoxData BoxData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UStaticMesh* IntactMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UStaticMesh* DamagedMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* DestroySound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* HitSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* DestroyEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* HitEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
    float Mass = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
    bool bEnablePhysicsOnHit = true;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    float CurrentHealth;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    bool bIsDestroyed = false;

    UFUNCTION(BlueprintCallable, Category = "Destructible")
    void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& HitLocation, const FVector& HitDirection);

    UFUNCTION(BlueprintCallable, Category = "Destructible")
    void DestroyBox(AActor* DestroyedBy);

    UFUNCTION(BlueprintCallable, Category = "Destructible")
    void LaunchBox(const FVector& LaunchDirection, float Force);

    UFUNCTION(BlueprintCallable, Category = "Destructible")
    void SpawnDebris();

    UFUNCTION(BlueprintPure, Category = "Destructible")
    bool IsDestroyed() const { return bIsDestroyed; }

    virtual void OnDestroyed_Implementation(AActor* DestroyedBy, float Damage);
    virtual void OnHitByProjectile_Implementation(AActor* Projectile, float Damage, const FHitResult& Hit);
    virtual bool CanBeDestroyed_Implementation() const;
    virtual float GetHealth_Implementation() const;
    virtual float GetMaxHealth_Implementation() const;
    virtual void TakeDamage_Implementation(float Damage, AActor* DamageCauser);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BoxMesh;

    void UpdateMeshState();
    void PlayDestroyEffects();
    void PlayHitEffects(const FVector& Location);
    void EnablePhysics();
};
