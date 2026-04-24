// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "Components/WidgetComponent.h"
#include "BaseEnemy.generated.h"

UENUM(BlueprintType)
enum class EEnemyState : uint8
{
    Idle        UMETA(DisplayName = "待机"),
    Patrol      UMETA(DisplayName = "巡逻"),
    Chase       UMETA(DisplayName = "追击"),
    Attack      UMETA(DisplayName = "攻击"),
    Stunned     UMETA(DisplayName = "眩晕"),
    Dead        UMETA(DisplayName = "死亡")
};

USTRUCT(BlueprintType)
struct FEnemyStats
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaxHealth = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MoveSpeed = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackDamage = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackRange = 150.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackCooldown = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float DetectionRange = 800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float StunDuration = 1.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyDeath);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyTakeDamage);

UCLASS()
class TEST_01_API ABaseEnemy : public ACharacter
{
    GENERATED_BODY()

public:
    ABaseEnemy(const FObjectInitializer& ObjectInitializer);

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    FEnemyStats Stats;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    EEnemyState CurrentState;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    float CurrentHealth;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnEnemyDeath OnDeath;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnEnemyTakeDamage OnTakeDamage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    TArray<AActor*> PatrolPoints;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    int32 CurrentPatrolIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* DeathSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* HitSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* DeathEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* HitEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UMaterialInterface* HitFlashMaterial;

    // 血量条Widget
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
    TObjectPtr<UWidgetComponent> HealthBarWidget;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    TSubclassOf<class UUserWidget> HealthBarWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    FVector HealthBarOffset = FVector(0.0f, 0.0f, 100.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    bool bShowHealthBar = true;  // 是否显示血量条

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    bool bUseDebugHealthBar = false;  // 是否使用Debug血量条（开发调试用）

    UFUNCTION(BlueprintCallable, Category = "Combat")
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable, Category = "Combat")
    virtual void Die();

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void Stun(float Duration);

    UFUNCTION(BlueprintPure, Category = "Respawn")
    float GetVoidThreshold() const { return VoidThreshold; }

    UFUNCTION(BlueprintCallable, Category = "State")
    void SetState(EEnemyState NewState);

    UFUNCTION(BlueprintPure, Category = "State")
    EEnemyState GetState() const { return CurrentState; }

    UFUNCTION(BlueprintPure, Category = "State")
    bool IsDead() const { return CurrentState == EEnemyState::Dead; }

    UFUNCTION(BlueprintPure, Category = "State")
    bool IsStunned() const { return CurrentState == EEnemyState::Stunned; }

    UFUNCTION(BlueprintCallable, Category = "AI")
    virtual void UpdateAI(float DeltaTime);

    UFUNCTION(BlueprintCallable, Category = "AI")
    AActor* GetTargetPlayer() const;

    UFUNCTION(BlueprintCallable, Category = "AI")
    bool IsPlayerInRange(float Range) const;

    UFUNCTION(BlueprintCallable, Category = "AI")
    void MoveToNextPatrolPoint();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY()
    float AttackCooldownTimer = 0.0f;

    UPROPERTY()
    float StunTimer = 0.0f;

    UPROPERTY()
    TArray<UMaterialInterface*> OriginalMaterials;

    UPROPERTY()
    FTimerHandle HitFlashTimerHandle;

    UFUNCTION()
    virtual void OnStateChanged(EEnemyState OldState, EEnemyState NewState);

    UFUNCTION()
    virtual void PerformAttack();

    // 掉落虚空检测
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
    float VoidThreshold = -5000.0f;  // 降低阈值，避免误触发

    UFUNCTION(BlueprintCallable, Category = "Respawn")
    void CheckVoidFall();

    // 碰撞伤害
    UFUNCTION()
    void OnCapsuleOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnStunEnded();

    void PlayHitEffects();
    void PlayDeathEffects();
    void FlashMesh();
    void RestoreOriginalMaterials();

    // 绘制血量条（Debug显示）
    void DrawHealthBar();

    // 更新UMG Widget血量条
    void UpdateHealthBar();
};
