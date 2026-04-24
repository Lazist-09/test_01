// Copyright Epic Games, Inc. All Rights Reserved.

#include "NotificationWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

UNotificationWidget::UNotificationWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
    , AnimationDuration(0.3f)
    , bIsAnimating(false)
    , bIsShowing(false)
    , AnimationTime(0.0f)
    , DisplayTimer(0.0f)
{
}

void UNotificationWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 初始状态：隐藏在屏幕右侧外
    SetRenderPosition(1.0f);
    
    // 确保Widget可见
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);

    // 绑定到事件总线
    BindToEventBus();

    UE_LOG(LogTemp, Log, TEXT("NotificationWidget constructed"));
}

void UNotificationWidget::NativeDestruct()
{
    UnbindFromEventBus();
    Super::NativeDestruct();
}

void UNotificationWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 更新动画
    if (bIsAnimating)
    {
        UpdateAnimation(InDeltaTime);
    }
    else if (bIsShowing)
    {
        // 正在显示状态，计时
        DisplayTimer += InDeltaTime;
        if (DisplayTimer >= CurrentMessage.DisplayDuration)
        {
            // 显示时间到，开始出场
            bIsAnimating = true;
            bIsShowing = false;
            AnimationTime = 0.0f;
            UE_LOG(LogTemp, Log, TEXT("Notification: Display time over, start exiting"));
        }
    }
    else if (MessageQueue.Num() > 0)
    {
        // 没有在动画且队列有消息，开始处理
        ProcessQueue();
    }
}

void UNotificationWidget::ShowNotification(const FText& Message, float Duration)
{
    FNotificationMessage Msg;
    Msg.Message = Message;
    Msg.DisplayDuration = Duration;

    ShowStyledNotification(Msg);
}

void UNotificationWidget::ShowStyledNotification(const FNotificationMessage& MessageData)
{
    // 添加到队列
    MessageQueue.Add(MessageData);

    UE_LOG(LogTemp, Log, TEXT("ShowStyledNotification: Queue size = %d, IsAnimating = %s"), 
        MessageQueue.Num(), bIsAnimating ? TEXT("true") : TEXT("false"));
}

void UNotificationWidget::ClearQueue()
{
    MessageQueue.Empty();
    
    if (bIsAnimating)
    {
        // 如果正在显示，立即开始隐藏
        bIsShowing = false;
        AnimationTime = 0.0f;
    }
}

void UNotificationWidget::OnNotificationReceived(const FAdventureEventData& EventData)
{
    if (EventData.EventType != EAdventureEventType::ShowNotification)
    {
        return;
    }

    FNotificationMessage Msg;
    Msg.Message = FText::FromString(EventData.Description);
    ShowStyledNotification(Msg);
}

void UNotificationWidget::ProcessQueue()
{
    if (MessageQueue.Num() == 0)
    {
        return;
    }

    // 取出第一条消息
    CurrentMessage = MessageQueue[0];
    MessageQueue.RemoveAt(0);

    StartShowingMessage(CurrentMessage);
}

void UNotificationWidget::StartShowingMessage(const FNotificationMessage& Message)
{
    UE_LOG(LogTemp, Log, TEXT("StartShowingMessage: %s"), *Message.Message.ToString());

    // 设置文本
    if (MessageTextBlock)
    {
        MessageTextBlock->SetText(Message.Message);
        MessageTextBlock->SetColorAndOpacity(FSlateColor(Message.TextColor));
    }

    // 设置背景
    if (NotificationBorder)
    {
        NotificationBorder->SetBrushColor(Message.BackgroundColor);
    }

    // 开始入场动画
    bIsAnimating = true;
    bIsShowing = true;  // 正在入场
    AnimationTime = 0.0f;
    DisplayTimer = 0.0f;
    
    // 确保从屏幕外开始
    SetRenderPosition(1.0f);
}

void UNotificationWidget::UpdateAnimation(float DeltaTime)
{
    if (bIsShowing)
    {
        // 入场动画：从屏幕外(1.0)到屏幕内(0.0)
        AnimationTime += DeltaTime;
        float Alpha = FMath::Clamp(AnimationTime / AnimationDuration, 0.0f, 1.0f);
        
        // ease-out 缓动
        float EasedAlpha = 1.0f - FMath::Pow(1.0f - Alpha, 3.0f);
        float CurrentOffset = FMath::Lerp(1.0f, 0.0f, EasedAlpha);
        
        SetRenderPosition(CurrentOffset);

        // 入场完成
        if (Alpha >= 1.0f)
        {
            // 入场完成，开始显示计时
            bIsAnimating = false;
            DisplayTimer = 0.0f;
            UE_LOG(LogTemp, Log, TEXT("Notification: Enter complete, start displaying for %.1f seconds"), CurrentMessage.DisplayDuration);
        }
    }
    else
    {
        // 出场动画：从屏幕内(0.0)到屏幕外(1.0)
        AnimationTime += DeltaTime;
        float Alpha = FMath::Clamp(AnimationTime / AnimationDuration, 0.0f, 1.0f);
        
        // ease-in 缓动
        float EasedAlpha = Alpha * Alpha;
        float CurrentOffset = FMath::Lerp(0.0f, 1.0f, EasedAlpha);
        
        SetRenderPosition(CurrentOffset);

        // 出场完成
        if (Alpha >= 1.0f)
        {
            bIsAnimating = false;
            SetRenderPosition(1.0f);  // 确保完全隐藏
            UE_LOG(LogTemp, Log, TEXT("Notification: Exit complete"));
            
            // 处理下一条消息
            if (MessageQueue.Num() > 0)
            {
                ProcessQueue();
            }
        }
    }
}

void UNotificationWidget::SetRenderPosition(float XOffset)
{
    // XOffset: 0.0 = 紧贴右边缘, 1.0 = 完全隐藏在屏幕右侧外
    // 800是控件宽度，所以位移范围是0到800
    // 当 XOffset=0 时，TranslateX=0，Widget紧贴右边缘
    // 当 XOffset=1 时，TranslateX=800，Widget完全移出屏幕
    float TranslateX = XOffset * 800.0f;
    
    // 控件尺寸: 800 x 200
    
    // 设置渲染变换
    FWidgetTransform Transform;
    Transform.Translation = FVector2D(TranslateX, 0.0f);
    Transform.Scale = FVector2D(1.0f, 1.0f);
    Transform.Angle = 0.0f;
    
    SetRenderTransform(Transform);
    
    UE_LOG(LogTemp, Verbose, TEXT("SetRenderPosition: XOffset=%.2f, TranslateX=%.1f"), XOffset, TranslateX);
}

void UNotificationWidget::FinishCurrentMessage()
{
    CurrentMessage = FNotificationMessage();
}

void UNotificationWidget::BindToEventBus()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    EventBus = UAdventureEventBus::Get(World);
    if (EventBus.IsValid())
    {
        FOnAdventureEvent Delegate;
        Delegate.BindDynamic(this, &UNotificationWidget::OnNotificationReceived);
        EventBus->RegisterListener(EAdventureEventType::ShowNotification, Delegate);

        UE_LOG(LogTemp, Log, TEXT("NotificationWidget bound to EventBus"));
    }
}

void UNotificationWidget::UnbindFromEventBus()
{
    if (EventBus.IsValid())
    {
        FOnAdventureEvent Delegate;
        Delegate.BindDynamic(this, &UNotificationWidget::OnNotificationReceived);
        EventBus->UnregisterListener(EAdventureEventType::ShowNotification, Delegate);

        EventBus.Reset();
    }
}
