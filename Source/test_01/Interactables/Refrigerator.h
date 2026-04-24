// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseInteractable.h"
#include "Refrigerator.generated.h"

class AAdventureCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAdsorptionRequested, AAdventureCharacter*, Character);

UCLASS()
class TEST_01_API ARefrigerator : public ABaseInteractable
{
    GENERATED_BODY()

public:
    ARefrigerator();

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refrigerator")
    bool bIsActive = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refrigerator")
    bool bCanBeAdsorbed = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refrigerator")
    float AdsorptionCooldown = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refrigerator")
    FVector AdsorptionOffset = FVector(100.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refrigerator")
    FRotator AdsorptionRotation = FRotator(0.0f, 180.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UMaterialInterface* ActiveMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UMaterialInterface* InactiveMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UMaterialInterface* GlowMaterial;  // 发光材质（用于高亮显示）

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* DoorOpenSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* DoorCloseSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* TransformationAura;

    UPROPERTY(BlueprintAssignable, Category = "Refrigerator")
    FOnAdsorptionRequested OnAdsorptionRequested;

    UFUNCTION(BlueprintCallable, Category = "Refrigerator")
    bool CanBeAdsorbed() const;

    UFUNCTION(BlueprintCallable, Category = "Refrigerator")
    void StartAdsorption(AAdventureCharacter* Character);

    UFUNCTION(BlueprintCallable, Category = "Refrigerator")
    void CompleteAdsorption();

    UFUNCTION(BlueprintCallable, Category = "Refrigerator")
    void SetActive(bool bNewActive);

    UFUNCTION(BlueprintPure, Category = "Refrigerator")
    bool IsActive() const { return bIsActive; }

    UFUNCTION(BlueprintPure, Category = "Refrigerator")
    FTransform GetAdsorptionTransform() const;

protected:
    virtual void BeginPlay() override;

    virtual bool CanInteract(AActor* InteractingActor) const override;
    virtual void Interact(AActor* InteractingActor) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> AdsorptionPoint;

    UPROPERTY()
    float CooldownTimer = 0.0f;

    UPROPERTY()
    bool bIsOnCooldown = false;

    UPROPERTY()
    AAdventureCharacter* PendingCharacter = nullptr;

    UFUNCTION()
    void OpenDoor();

    UFUNCTION()
    void CloseDoor();

    UFUNCTION()
    void OnCooldownComplete();

    void UpdateVisualState();
    void StartCooldown();

    // 覆盖高亮方法，使用发光材质
    virtual void ApplyHighlight() override;
    virtual void RemoveHighlight() override;
};
