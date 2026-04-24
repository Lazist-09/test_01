// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AdventureHUD.generated.h"

UCLASS()
class TEST_01_API AAdventureHUD : public AHUD
{
    GENERATED_BODY()

public:
    AAdventureHUD();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void DrawHUD() override;

    // 绘制血量条
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void DrawHealthBar();

    // 绘制其他UI元素
    UFUNCTION(BlueprintCallable, Category = "HUD")
    void DrawCrosshair();

    // 更新血量显示
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void UpdateHealthDisplay(float CurrentHealth, float MaxHealth);

    // 绘制游戏时间
    UFUNCTION(BlueprintCallable, Category = "HUD|Game")
    void DrawGameTime();

protected:
    // 血量条配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FVector2D HealthBarPosition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FVector2D HealthBarSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FLinearColor HealthBarBackgroundColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FLinearColor HealthBarFillColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FLinearColor HealthBarLowColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    float LowHealthThreshold;

    // 当前血量值（缓存）
    UPROPERTY(BlueprintReadOnly, Category = "HUD|Health")
    float CurrentHealthValue;

    UPROPERTY(BlueprintReadOnly, Category = "HUD|Health")
    float MaxHealthValue;

    // 字体
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    UFont* HUDFont;

    // 游戏时间显示配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FVector2D GameTimePosition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Config")
    FLinearColor GameTimeColor;

    // 获取玩家角色
    class AAdventureCharacter* GetPlayerCharacter() const;

    // 获取游戏模式
    class AAdventureGameMode* GetGameMode() const;

    // ========== 通知系统 ==========
public:
    // 显示通知消息
    UFUNCTION(BlueprintCallable, Category = "HUD|Notification")
    void ShowNotification(const FText& Message, float Duration = 3.0f);

    // 显示通知（带样式）
    UFUNCTION(BlueprintCallable, Category = "HUD|Notification")
    void ShowStyledNotification(const FText& Message, const FLinearColor& BgColor, const FLinearColor& TextColor, float Duration = 3.0f);

    // 获取通知Widget
    UFUNCTION(BlueprintPure, Category = "HUD|Notification")
    class UNotificationWidget* GetNotificationWidget() const { return NotificationWidget; }

protected:
    // 初始化通知系统
    void InitializeNotificationSystem();

    // 通知Widget配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Notification")
    TSubclassOf<class UNotificationWidget> NotificationWidgetClass;

    // 通知Widget实例
    UPROPERTY(BlueprintReadOnly, Category = "HUD|Notification")
    class UNotificationWidget* NotificationWidget;
};
