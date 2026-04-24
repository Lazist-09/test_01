// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../Events/AdventureEventBus.h"
#include "NotificationWidget.generated.h"

USTRUCT(BlueprintType)
struct FNotificationMessage
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Notification")
    FText Message;

    UPROPERTY(BlueprintReadWrite, Category = "Notification")
    float DisplayDuration;

    UPROPERTY(BlueprintReadWrite, Category = "Notification")
    FLinearColor BackgroundColor;

    UPROPERTY(BlueprintReadWrite, Category = "Notification")
    FLinearColor TextColor;

    FNotificationMessage()
        : DisplayDuration(3.0f)
        , BackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f))
        , TextColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f))
    {
    }
};

UCLASS()
class TEST_01_API UNotificationWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UNotificationWidget(const FObjectInitializer& ObjectInitializer);

    // 显示通知消息
    UFUNCTION(BlueprintCallable, Category = "Notification")
    void ShowNotification(const FText& Message, float Duration = 3.0f);

    // 显示带自定义样式的通知
    UFUNCTION(BlueprintCallable, Category = "Notification")
    void ShowStyledNotification(const FNotificationMessage& MessageData);

    // 清空消息队列
    UFUNCTION(BlueprintCallable, Category = "Notification")
    void ClearQueue();

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    // 绑定到UMG控件的委托
    UFUNCTION()
    void OnNotificationReceived(const FAdventureEventData& EventData);

    // 处理消息队列
    void ProcessQueue();

    // 开始显示消息
    void StartShowingMessage(const FNotificationMessage& Message);

    // 更新动画
    void UpdateAnimation(float DeltaTime);

    // 设置渲染变换 - 直接控制位置
    void SetRenderPosition(float XOffset);

    // 完成当前消息显示
    void FinishCurrentMessage();

    // 绑定事件总线
    void BindToEventBus();
    void UnbindFromEventBus();

protected:
    // UI组件（在蓝图中绑定）
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    class UBorder* NotificationBorder;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    class UTextBlock* MessageTextBlock;

    // 配置属性
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
    float AnimationDuration; // 动画持续时间（秒）

    // 消息队列
    UPROPERTY(BlueprintReadOnly, Category = "Queue")
    TArray<FNotificationMessage> MessageQueue;

    UPROPERTY(BlueprintReadOnly, Category = "Queue")
    FNotificationMessage CurrentMessage;

    // 动画状态
    UPROPERTY(BlueprintReadOnly, Category = "State")
    bool bIsAnimating;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    bool bIsShowing;  // true = 正在显示/入场, false = 正在隐藏/出场

    UPROPERTY(BlueprintReadOnly, Category = "State")
    float AnimationTime;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    float DisplayTimer;

    // 事件总线引用
    UPROPERTY()
    TWeakObjectPtr<UAdventureEventBus> EventBus;
};
