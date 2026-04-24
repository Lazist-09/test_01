// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AdsorptionComponent.generated.h"

class ARefrigerator;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAdsorptionStarted, ARefrigerator*, TargetRefrigerator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAdsorptionCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAdsorptionCancelled);

USTRUCT(BlueprintType)
struct FAdsorptionConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float DetectionRadius = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AdsorptionSpeed = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float SnapDistance = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AdsorptionDelay = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector SurfaceOffset = FVector(0.0f, 0.0f, 0.0f);
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TEST_01_API UAdsorptionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UAdsorptionComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(BlueprintAssignable, Category = "Adsorption")
    FOnAdsorptionStarted OnAdsorptionStarted;

    UPROPERTY(BlueprintAssignable, Category = "Adsorption")
    FOnAdsorptionCompleted OnAdsorptionCompleted;

    UPROPERTY(BlueprintAssignable, Category = "Adsorption")
    FOnAdsorptionCancelled OnAdsorptionCancelled;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Adsorption")
    FAdsorptionConfig Config;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Adsorption")
    bool bAutoTransformOnComplete = true; // 按E后自动变身（获得技能模型）

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Adsorption")
    TSubclassOf<AActor> ValidTargetClass;

    UFUNCTION(BlueprintCallable, Category = "Adsorption")
    void StartAdsorption(ARefrigerator* Target);

    UFUNCTION(BlueprintCallable, Category = "Adsorption")
    void CancelAdsorption();

    UFUNCTION(BlueprintCallable, Category = "Adsorption")
    bool IsAdsorbing() const { return bIsAdsorbing; }

    UFUNCTION(BlueprintCallable, Category = "Adsorption")
    ARefrigerator* GetCurrentTarget() const { return CurrentTarget; }

    UFUNCTION(BlueprintCallable, Category = "Adsorption")
    ARefrigerator* FindNearestRefrigerator();

protected:
    UPROPERTY()
    ARefrigerator* CurrentTarget = nullptr;

    UPROPERTY()
    bool bIsAdsorbing = false;

    UPROPERTY()
    FVector TargetPosition;

    UPROPERTY()
    FRotator TargetRotation;

    UPROPERTY()
    float AdsorptionProgress = 0.0f;

    UPROPERTY()
    FVector StartPosition;

    UPROPERTY()
    FRotator StartRotation;

    UPROPERTY()
    float AdsorptionTimer = 0.0f;

    void UpdateAdsorption(float DeltaTime);
    void CompleteAdsorption();
    void SnapToSurface();
};
