// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventureHUD.h"
#include "../Characters/AdventureCharacter.h"
#include "../Game/AdventureGameMode.h"
#include "NotificationWidget.h"
#include "../Events/AdventureEventBus.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

AAdventureHUD::AAdventureHUD()
{
    // 默认血量条位置和大小
    HealthBarPosition = FVector2D(20.0f, 20.0f);
    HealthBarSize = FVector2D(200.0f, 30.0f);

    // 默认颜色
    HealthBarBackgroundColor = FLinearColor(0.2f, 0.2f, 0.2f, 0.8f);
    HealthBarFillColor = FLinearColor(0.0f, 0.8f, 0.0f, 1.0f);
    HealthBarLowColor = FLinearColor(0.8f, 0.0f, 0.0f, 1.0f);

    // 低血量阈值
    LowHealthThreshold = 0.3f;

    // 初始化血量值
    CurrentHealthValue = 100.0f;
    MaxHealthValue = 100.0f;

    // 游戏时间显示配置
    GameTimePosition = FVector2D(20.0f, 60.0f);
    GameTimeColor = FLinearColor::White;

    // 加载默认字体
    static ConstructorHelpers::FObjectFinder<UFont> FontObj(TEXT("/Engine/EngineFonts/Roboto"));
    if (FontObj.Succeeded())
    {
        HUDFont = FontObj.Object;
    }

    // 初始化通知Widget
    NotificationWidget = nullptr;
}

void AAdventureHUD::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log, TEXT("AdventureHUD BeginPlay"));

    // 初始化通知系统
    InitializeNotificationSystem();
}

void AAdventureHUD::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 每帧更新血量显示
    AAdventureCharacter* PlayerCharacter = GetPlayerCharacter();
    if (PlayerCharacter)
    {
        UpdateHealthDisplay(PlayerCharacter->GetCurrentHealth(), PlayerCharacter->GetMaxHealth());
    }
}

void AAdventureHUD::DrawHUD()
{
    Super::DrawHUD();

    // 绘制血量条
    DrawHealthBar();

    // 绘制游戏时间
    DrawGameTime();

    // 绘制准星
    DrawCrosshair();
}

void AAdventureHUD::DrawHealthBar()
{
    if (!Canvas)
    {
        return;
    }

    // 计算血量百分比
    float HealthPercent = (MaxHealthValue > 0.0f) ? (CurrentHealthValue / MaxHealthValue) : 0.0f;
    HealthPercent = FMath::Clamp(HealthPercent, 0.0f, 1.0f);

    // 绘制背景
    FCanvasTileItem BackgroundTile(
        HealthBarPosition,
        HealthBarSize,
        HealthBarBackgroundColor
    );
    BackgroundTile.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(BackgroundTile);

    // 绘制血量填充
    FVector2D FillSize = HealthBarSize;
    FillSize.X *= HealthPercent;

    // 根据血量选择颜色
    FLinearColor FillColor = (HealthPercent <= LowHealthThreshold) ? HealthBarLowColor : HealthBarFillColor;

    FCanvasTileItem FillTile(
        HealthBarPosition,
        FillSize,
        FillColor
    );
    FillTile.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(FillTile);

    // 绘制边框
    FCanvasBoxItem BorderBox(
        HealthBarPosition,
        HealthBarSize
    );
    BorderBox.SetColor(FLinearColor::White);
    BorderBox.LineThickness = 2.0f;
    Canvas->DrawItem(BorderBox);

    // 绘制血量文字
    if (HUDFont)
    {
        FString HealthText = FString::Printf(TEXT("%.0f / %.0f"), CurrentHealthValue, MaxHealthValue);

        // 计算文字位置（居中）
        float TextX = HealthBarPosition.X + HealthBarSize.X / 2.0f;
        float TextY = HealthBarPosition.Y + HealthBarSize.Y / 2.0f - 10.0f;

        FCanvasTextItem TextItem(
            FVector2D(TextX, TextY),
            FText::FromString(HealthText),
            HUDFont,
            FLinearColor::White
        );
        TextItem.bCentreX = true;
        TextItem.bCentreY = true;
        Canvas->DrawItem(TextItem);
    }
}

void AAdventureHUD::DrawCrosshair()
{
    if (!Canvas)
    {
        return;
    }

    // 简单的十字准星
    float CenterX = Canvas->ClipX / 2.0f;
    float CenterY = Canvas->ClipY / 2.0f;
    float CrosshairSize = 10.0f;
    float LineThickness = 2.0f;

    // 水平线
    FCanvasTileItem HorizontalLine(
        FVector2D(CenterX - CrosshairSize, CenterY - LineThickness / 2.0f),
        FVector2D(CrosshairSize * 2.0f, LineThickness),
        FLinearColor::White
    );
    Canvas->DrawItem(HorizontalLine);

    // 垂直线
    FCanvasTileItem VerticalLine(
        FVector2D(CenterX - LineThickness / 2.0f, CenterY - CrosshairSize),
        FVector2D(LineThickness, CrosshairSize * 2.0f),
        FLinearColor::White
    );
    Canvas->DrawItem(VerticalLine);
}

void AAdventureHUD::DrawGameTime()
{
    if (!Canvas || !HUDFont)
    {
        return;
    }

    // 获取游戏时间
    AAdventureGameMode* GameMode = GetGameMode();
    if (!GameMode)
    {
        return;
    }

    float ElapsedTime = GameMode->GetElapsedTime();
    
    // 格式化为分:秒
    int32 Minutes = FMath::FloorToInt(ElapsedTime / 60.0f);
    int32 Seconds = FMath::FloorToInt(ElapsedTime) % 60;
    int32 Milliseconds = FMath::FloorToInt((ElapsedTime - FMath::FloorToInt(ElapsedTime)) * 100.0f);
    
    FString TimeText = FString::Printf(TEXT("Time: %02d:%02d.%02d"), Minutes, Seconds, Milliseconds);

    // 绘制时间文字
    FCanvasTextItem TextItem(
        GameTimePosition,
        FText::FromString(TimeText),
        HUDFont,
        GameTimeColor
    );
    TextItem.bCentreX = false;
    TextItem.bCentreY = false;
    Canvas->DrawItem(TextItem);
}

void AAdventureHUD::UpdateHealthDisplay(float CurrentHealth, float MaxHealth)
{
    CurrentHealthValue = CurrentHealth;
    MaxHealthValue = MaxHealth;
}

AAdventureCharacter* AAdventureHUD::GetPlayerCharacter() const
{
    APlayerController* PlayerController = GetOwningPlayerController();
    if (PlayerController)
    {
        return Cast<AAdventureCharacter>(PlayerController->GetPawn());
    }
    return nullptr;
}

AAdventureGameMode* AAdventureHUD::GetGameMode() const
{
    return Cast<AAdventureGameMode>(UGameplayStatics::GetGameMode(GetWorld()));
}

void AAdventureHUD::InitializeNotificationSystem()
{
    if (!NotificationWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("NotificationWidgetClass is not set! Notification system disabled."));
        return;
    }

    // 创建通知Widget
    APlayerController* PlayerController = GetOwningPlayerController();
    if (!PlayerController)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot create NotificationWidget: PlayerController is null!"));
        return;
    }

    NotificationWidget = CreateWidget<UNotificationWidget>(PlayerController, NotificationWidgetClass);
    if (NotificationWidget)
    {
        NotificationWidget->AddToViewport(100);  // 高ZOrder确保在最上层
        UE_LOG(LogTemp, Log, TEXT("NotificationWidget created and added to viewport"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to create NotificationWidget!"));
    }
}

void AAdventureHUD::ShowNotification(const FText& Message, float Duration)
{
    if (NotificationWidget)
    {
        NotificationWidget->ShowNotification(Message, Duration);
    }
    else
    {
        // 如果Widget未创建，通过事件总线发送
        UAdventureEventBus* EventBus = UAdventureEventBus::Get(GetWorld());
        if (EventBus)
        {
            EventBus->ShowNotification(Message, Duration);
        }
    }
}

void AAdventureHUD::ShowStyledNotification(const FText& Message, const FLinearColor& BgColor, const FLinearColor& TextColor, float Duration)
{
    if (NotificationWidget)
    {
        FNotificationMessage MsgData;
        MsgData.Message = Message;
        MsgData.DisplayDuration = Duration;
        MsgData.BackgroundColor = BgColor;
        MsgData.TextColor = TextColor;
        NotificationWidget->ShowStyledNotification(MsgData);
    }
    else
    {
        // 如果Widget未创建，通过事件总线发送
        UAdventureEventBus* EventBus = UAdventureEventBus::Get(GetWorld());
        if (EventBus)
        {
            FNotificationEventData Data;
            Data.Message = Message;
            Data.DisplayDuration = Duration;
            Data.BackgroundColor = BgColor;
            Data.TextColor = TextColor;
            EventBus->BroadcastNotification(Data);
        }
    }
}
