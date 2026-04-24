// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseInteractable.generated.h"

UENUM(BlueprintType)
enum class EInteractableType : uint8
{
    None            UMETA(DisplayName = "无"),
    Refrigerator    UMETA(DisplayName = "冰箱"),
    VendingMachine  UMETA(DisplayName = "自动售卖机"),
    Door            UMETA(DisplayName = "门"),
    Switch          UMETA(DisplayName = "开关"),
    Collectible     UMETA(DisplayName = "收集物")
};

USTRUCT(BlueprintType)
struct FInteractionData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UTexture2D* Icon = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bRequiresKeyItem = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName KeyItemID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bIsOneTimeUse = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteracted, AActor*, InteractingActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractionAvailable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractionUnavailable);

UCLASS(Abstract)
class TEST_01_API ABaseInteractable : public AActor
{
    GENERATED_BODY()

public:
    ABaseInteractable();

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    EInteractableType InteractableType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    FInteractionData InteractionData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionRadius = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    bool bCanInteract = true;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteracted OnInteracted;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionAvailable OnInteractionAvailable;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionUnavailable OnInteractionUnavailable;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
    UMaterialInterface* HighlightMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* InteractionSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* InteractionEffect;

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    virtual bool CanInteract(AActor* InteractingActor) const;

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    virtual void Interact(AActor* InteractingActor);

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    virtual void OnBeginFocus(AActor* InteractingActor);

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    virtual void OnEndFocus(AActor* InteractingActor);

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    bool IsInRange(AActor* InteractingActor) const;

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FORCEINLINE EInteractableType GetInteractableType() const { return InteractableType; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BaseMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<class USphereComponent> InteractionTrigger;

    UPROPERTY()
    TArray<UMaterialInterface*> OriginalMaterials;

    UPROPERTY()
    bool bIsFocused = false;

    UPROPERTY()
    bool bHasBeenUsed = false;

    UFUNCTION()
    virtual void OnInteractionTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    virtual void OnInteractionTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

    virtual void ApplyHighlight();
    virtual void RemoveHighlight();
    virtual void PlayInteractionEffects();
};
