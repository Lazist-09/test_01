// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class ABaseEnemy;

UCLASS()
class TEST_01_API AEnemyAIController : public AAIController
{
    GENERATED_BODY()

public:
    AEnemyAIController(const FObjectInitializer& ObjectInitializer);

    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "AI")
    ABaseEnemy* GetControlledEnemy() const;

    UFUNCTION(BlueprintCallable, Category = "AI")
    bool HasValidTarget() const;

    UFUNCTION(BlueprintCallable, Category = "AI")
    AActor* GetCurrentTarget() const { return CurrentTarget; }

    UFUNCTION(BlueprintCallable, Category = "AI")
    void SetCurrentTarget(AActor* NewTarget);

    UFUNCTION(BlueprintCallable, Category = "AI")
    void ClearTarget();

    UFUNCTION(BlueprintCallable, Category = "AI")
    void MoveToTarget(AActor* Target, float AcceptanceRadius = 50.0f);

    // 注意：StopMovement在父类AController中已存在，不能加UFUNCTION
    void StopEnemyMovement();

    UFUNCTION(BlueprintCallable, Category = "AI")
    bool IsTargetInRange(float Range) const;

    UFUNCTION(BlueprintCallable, Category = "AI")
    float GetDistanceToTarget() const;

    UFUNCTION(BlueprintCallable, Category = "AI|Vision")
    bool IsTargetInVision() const;

    UFUNCTION(BlueprintCallable, Category = "AI|Vision")
    bool HasLineOfSightToTarget() const;

protected:
    UPROPERTY()
    TObjectPtr<ABaseEnemy> ControlledEnemy;

    UPROPERTY()
    TObjectPtr<AActor> CurrentTarget;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    float UpdateInterval = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    float TargetSearchRadius = 2000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    bool bAutoSearchTarget = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    TSubclassOf<AActor> TargetClass;

    // 视野检测
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Vision")
    float VisionAngle = 120.0f;  // 视野角度（度）

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Vision")
    bool bRequireLineOfSight = true;  // 是否需要视线

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Vision")
    float RotationSpeed = 10.0f;  // 转向速度（每帧转向速度，值越大转向越快）

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Movement")
    float MovementSpeedScale = 1.0f;  // 移动速度缩放

    float UpdateTimer = 0.0f;

    virtual void UpdateAI(float DeltaTime);

    UFUNCTION()
    virtual void SearchForTarget();

    UFUNCTION()
    virtual void OnTargetFound(AActor* FoundTarget);

    UFUNCTION()
    virtual void OnTargetLost();

    UFUNCTION()
    virtual void UpdateMovement(float DeltaTime);

    UFUNCTION()
    virtual void UpdateAttack();

    virtual void BeginPlay() override;
};
