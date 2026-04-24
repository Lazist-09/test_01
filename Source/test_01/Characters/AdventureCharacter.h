// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "AdventureCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UTransformationComponent;
class UAdsorptionComponent;

UENUM(BlueprintType)
enum class ECharacterState : uint8
{
    Normal          UMETA(DisplayName = "普通状态"),
    SkillForm       UMETA(DisplayName = "技能形态-收起"),
    SkillFormActive UMETA(DisplayName = "技能形态-举起"),
    Transforming    UMETA(DisplayName = "变身中")
};

UCLASS()
class TEST_01_API AAdventureCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AAdventureCharacter(const FObjectInitializer& ObjectInitializer);

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void BeginPlay() override;
    virtual void PossessedBy(AController* NewController) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> FireAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> ToggleSkillAction; // Q键切换技能形态

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UTransformationComponent> TransformationComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UAdsorptionComponent> AdsorptionComp;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    TSubclassOf<ACharacter> SkillFormClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    USkeletalMesh* NormalMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
    USkeletalMesh* SkillFormMesh;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    ECharacterState CurrentState;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float NormalWalkSpeed = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float SkillFormWalkSpeed = 400.0f;

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    void TransformToSkillForm();

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    void TransformToNormal();

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    bool IsInSkillForm() const { return CurrentState == ECharacterState::SkillForm || CurrentState == ECharacterState::SkillFormActive; }

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    bool IsInSkillFormActive() const { return CurrentState == ECharacterState::SkillFormActive; }

    UFUNCTION(BlueprintCallable, Category = "Transformation")
    void ToggleSkillFormActive(); // Q键切换举起/收起枪

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void FireColaCan();

    UFUNCTION(BlueprintCallable, Category = "Components")
    UAdsorptionComponent* GetAdsorptionComp() const { return AdsorptionComp; }

    // 血量系统
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
    float MaxHealth = 100.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Health")
    float CurrentHealth = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
    bool bIsDead = false;

    UFUNCTION(BlueprintCallable, Category = "Health")
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable, Category = "Health")
    void Die();

    UFUNCTION(BlueprintCallable, Category = "Health")
    void Respawn();

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetHealthPercent() const { return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const { return MaxHealth; }

    // 重生系统
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
    FVector RespawnLocation;

    UPROPERTY(BlueprintReadOnly, Category = "Respawn")
    bool bHasCheckpoint = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
    float VoidThreshold = -1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
    float RespawnDelay = 2.0f;

    UFUNCTION(BlueprintCallable, Category = "Respawn")
    void SetRespawnLocation(const FVector& NewLocation);

    UFUNCTION(BlueprintPure, Category = "Respawn")
    bool HasCheckpoint() const { return bHasCheckpoint; }

    UFUNCTION(BlueprintCallable, Category = "Respawn")
    FVector GetRespawnLocation() const;

protected:
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void OnFirePressed();

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    TSubclassOf<class AColaCanProjectile> ColaCanClass;

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    FVector ProjectileSpawnOffset = FVector(100.0f, 0.0f, 50.0f);

    UPROPERTY(EditAnywhere, Category = "Combat")
    float FireCooldown = 0.5f;

    float LastFireTime = 0.0f;

    // 掉落虚空检测
    void CheckVoidFall();

    // 死亡效果
    UPROPERTY(EditAnywhere, Category = "Effects")
    UParticleSystem* DeathEffect;

    UPROPERTY(EditAnywhere, Category = "Effects")
    USoundBase* DeathSound;

    FTimerHandle RespawnTimerHandle;
};
