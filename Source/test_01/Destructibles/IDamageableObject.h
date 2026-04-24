// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "IDamageableObject.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UIDamageableObject : public UInterface
{
    GENERATED_BODY()
};

class TEST_01_API IIDamageableObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    void OnDestroyed(AActor* DestroyedBy, float Damage);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    void OnHitByProjectile(AActor* Projectile, float Damage, const FHitResult& Hit);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    bool CanBeDestroyed() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    float GetHealth() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damageable")
    void TakeDamage(float Damage, AActor* DamageCauser);
};
