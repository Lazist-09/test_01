// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemy.h"
#include "TargetDummy.generated.h"

UENUM(BlueprintType)
enum class EDummyType : uint8
{
    Basic       UMETA(DisplayName = "基础靶子"),
    Armored     UMETA(DisplayName = "装甲靶子"),
    Explosive   UMETA(DisplayName = "爆炸靶子"),
    Moving      UMETA(DisplayName = "移动靶子")
};

USTRUCT(BlueprintType)
struct FDummyConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EDummyType DummyType = EDummyType::Basic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float HealthMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bShowDamageNumbers = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bResetAfterTime = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ResetTime = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bTrackHitCount = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDummyHit, float, Damage, FVector, HitLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDummyReset, int32, HitCount);

UCLASS()
class TEST_01_API ATargetDummy : public ABaseEnemy
{
    GENERATED_BODY()

public:
    ATargetDummy(const FObjectInitializer& ObjectInitializer);

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dummy")
    FDummyConfig DummyConfig;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnDummyHit OnDummyHit;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnDummyReset OnDummyReset;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    USkeletalMesh* IntactMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    USkeletalMesh* DamagedMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    USkeletalMesh* DestroyedMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    TSubclassOf<class UUserWidget> DamageNumberWidgetClass;

    UPROPERTY(BlueprintReadOnly, Category = "Stats")
    int32 HitCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Stats")
    float TotalDamageTaken = 0.0f;

    UFUNCTION(BlueprintCallable, Category = "Dummy")
    void ResetDummy();

    UFUNCTION(BlueprintCallable, Category = "Dummy")
    void ShowDamageNumber(float Damage, const FVector& Location);

    UFUNCTION(BlueprintCallable, Category = "Dummy")
    void SetDummyType(EDummyType NewType);

    UFUNCTION(BlueprintPure, Category = "Dummy")
    EDummyType GetDummyType() const { return DummyConfig.DummyType; }

    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
    virtual void Die() override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY()
    float InitialHealth;

    UPROPERTY()
    FVector InitialLocation;

    UPROPERTY()
    FRotator InitialRotation;

    UPROPERTY()
    FTimerHandle ResetTimerHandle;

    void UpdateMeshByHealth();
    void StartResetTimer();
    void OnResetTimerComplete();

    UFUNCTION()
    void OnRep_HitCount();
};
