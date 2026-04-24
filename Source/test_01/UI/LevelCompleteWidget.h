// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/VerticalBox.h"
#include "LevelCompleteWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRestartLevel);

UCLASS()
class TEST_01_API ULevelCompleteWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    ULevelCompleteWidget(const FObjectInitializer& ObjectInitializer);

    // 显示成功界面
    UFUNCTION(BlueprintCallable, Category = "LevelComplete")
    void ShowLevelComplete(float GameTime);

    // 隐藏成功界面
    UFUNCTION(BlueprintCallable, Category = "LevelComplete")
    void HideLevelComplete();

    // 重新开始关卡按钮事件
    UFUNCTION(BlueprintCallable, Category = "LevelComplete")
    void OnRestartButtonClicked();

    // 委托：重新开始关卡
    UPROPERTY(BlueprintAssignable, Category = "LevelComplete")
    FOnRestartLevel OnRestartLevel;

protected:
    virtual void NativeConstruct() override;
    
    // 允许Widget在暂停时Tick（如果需要）
    virtual bool Initialize() override;

    // 绑定到UMG控件的文本（在蓝图中绑定）
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    class UTextBlock* TimeTextBlock;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    class UButton* RestartButton;
    
    // 用于在运行时查找按钮
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
    class UVerticalBox* VerticalBox;

    UFUNCTION()
    void HandleRestartButtonClicked();
    
    // 蓝图中手动绑定的按钮点击事件
    UFUNCTION(BlueprintCallable, Category = "LevelComplete")
    void BindRestartButton(UButton* Button);
    
    // 运行时查找并绑定按钮
    void FindAndBindRestartButton();
    
    // 配置按钮属性以确保可以点击
    void ConfigureButtonForClicking(UButton* Button);
};
