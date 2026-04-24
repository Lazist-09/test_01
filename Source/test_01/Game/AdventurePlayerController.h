// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AdventurePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class AAdventureCharacter;
class ABaseInteractable;

UENUM(BlueprintType)
enum class EInputMode : uint8
{
    Game        UMETA(DisplayName = "游戏模式"),
    UI          UMETA(DisplayName = "UI模式"),
    GameAndUI   UMETA(DisplayName = "游戏+UI模式")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPauseRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableFocused, ABaseInteractable*, Interactable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractableLostFocus);

UCLASS()
class TEST_01_API AAdventurePlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AAdventurePlayerController();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupInputComponent() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> PauseAction;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnPauseRequested OnPauseRequested;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnInteractableFocused OnInteractableFocused;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnInteractableLostFocus OnInteractableLostFocus;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionCheckDistance = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionCheckRadius = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionCheckInterval = 0.1f; // 检测间隔（秒）

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    bool bUseCameraDirection = true; // 使用摄像机方向而非角色方向

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    bool bUseSphereSweep = true; // 使用球体扫掠而非射线

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    bool bCheckOcclusion = true; // 检测是否被遮挡

    UPROPERTY(BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<ABaseInteractable> CurrentFocusedInteractable;

    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetInputModeGame();

    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetInputModeUI();

    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetInputModeGameAndUI();

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void CheckForInteractables();

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void Interact();

    UFUNCTION(BlueprintPure, Category = "Player")
    AAdventureCharacter* GetAdventureCharacter() const;

protected:
    UPROPERTY()
    EInputMode CurrentInputMode;

    float InteractionCheckTimer = 0.0f; // 检测计时器

    UFUNCTION()
    void OnInteractPressed();

    UFUNCTION()
    void OnPausePressed();

    UFUNCTION()
    void OnFocusInteractable(ABaseInteractable* Interactable);

    UFUNCTION()
    void OnLoseFocusInteractable();
};
