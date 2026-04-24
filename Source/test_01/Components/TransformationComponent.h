// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TransformationComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTransformationComplete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRevertComplete);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TEST_01_API UTransformationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UTransformationComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(BlueprintAssignable, Category = "Transformation")
    FOnTransformationComplete OnTransformationComplete;

    UPROPERTY(BlueprintAssignable, Category = "Transformation")
    FOnRevertComplete OnRevertComplete;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    float TransformationDuration = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    float TransformationCooldown = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    bool bAutoRevert = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    USoundBase* TransformSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    USoundBase* RevertSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    UParticleSystem* TransformEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    UParticleSystem* RevertEffect;

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    void StartTransformation();

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    void RevertTransformation();

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    bool CanTransform() const;

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    bool IsTransformed() const { return bIsTransformed; }

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    float GetRemainingTime() const { return RemainingTime; }

protected:
    UPROPERTY()
    bool bIsTransformed = false;

    UPROPERTY()
    bool bIsOnCooldown = false;

    UPROPERTY()
    float RemainingTime = 0.0f;

    UPROPERTY()
    float CooldownRemaining = 0.0f;

    UPROPERTY()
    FTimerHandle TransformationTimerHandle;

    UFUNCTION()
    void OnTransformationTimerComplete();

    UFUNCTION()
    void OnCooldownTimerComplete();

    void PlayTransformEffects();
    void PlayRevertEffects();
};
