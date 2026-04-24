// Copyright Epic Games, Inc. All Rights Reserved.

#include "LevelCompleteWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"

ULevelCompleteWidget::ULevelCompleteWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

bool ULevelCompleteWidget::Initialize()
{
    bool Success = Super::Initialize();
    
    if (Success)
    {
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Initialize called"));
    }
    
    return Success;
}

void ULevelCompleteWidget::NativeConstruct()
{
    Super::NativeConstruct();

    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: NativeConstruct called"));

    // 尝试查找并绑定按钮
    FindAndBindRestartButton();
}

void ULevelCompleteWidget::ShowLevelComplete(float GameTime)
{
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: ShowLevelComplete called, time=%.2f"), GameTime);

    // 显示本Widget
    SetVisibility(ESlateVisibility::Visible);

    // 更新用时显示
    if (TimeTextBlock)
    {
        int32 Minutes = FMath::FloorToInt(GameTime / 60.0f);
        int32 Seconds = FMath::FloorToInt(GameTime) % 60;
        int32 Milliseconds = FMath::FloorToInt((GameTime - FMath::FloorToInt(GameTime)) * 100.0f);
        
        FString TimeString = FString::Printf(TEXT("%02d:%02d.%02d"), Minutes, Seconds, Milliseconds);
        TimeTextBlock->SetText(FText::FromString(TimeString));
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Time display updated to %s"), *TimeString);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("LevelCompleteWidget: TimeTextBlock is null!"));
    }

    // 确保按钮已绑定
    if (!RestartButton)
    {
        FindAndBindRestartButton();
    }
    
    // 验证按钮绑定状态
    if (RestartButton)
    {
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Restart button is ready for clicking"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("LevelCompleteWidget: RestartButton is still null! Button won't work!"));
    }

    // 显示鼠标光标并设置输入模式（必须在暂停之前）
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        PlayerController->bShowMouseCursor = true;
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerController->SetInputMode(InputMode);
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Input mode set to UIOnly"));
    }

    // 暂停游戏
    UGameplayStatics::SetGamePaused(GetWorld(), true);
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Game paused"));
}

void ULevelCompleteWidget::HideLevelComplete()
{
    SetVisibility(ESlateVisibility::Hidden);

    // 恢复游戏
    UGameplayStatics::SetGamePaused(GetWorld(), false);

    // 隐藏鼠标光标
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        PlayerController->bShowMouseCursor = false;
        PlayerController->SetInputMode(FInputModeGameOnly());
    }
}

void ULevelCompleteWidget::OnRestartButtonClicked()
{
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: ========================================"));
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: RESTART BUTTON CLICKED!"));
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: ========================================"));

    // 恢复游戏状态
    UGameplayStatics::SetGamePaused(GetWorld(), false);
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Game unpaused"));

    // 触发重新开始事件
    OnRestartLevel.Broadcast();
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Restart event broadcasted"));

    // 重新加载当前关卡
    FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(GetWorld());
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Reloading level: %s"), *CurrentLevelName);
    UGameplayStatics::OpenLevel(GetWorld(), FName(*CurrentLevelName));
}

void ULevelCompleteWidget::HandleRestartButtonClicked()
{
    OnRestartButtonClicked();
}

void ULevelCompleteWidget::BindRestartButton(UButton* Button)
{
    if (Button)
    {
        Button->OnClicked.AddDynamic(this, &ULevelCompleteWidget::HandleRestartButtonClicked);
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Restart button bound manually"));
    }
}

void ULevelCompleteWidget::FindAndBindRestartButton()
{
    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Finding RestartButton in widget hierarchy..."));

    // 如果已经通过BindWidgetOptional绑定了，确保点击事件也绑定
    if (RestartButton)
    {
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: RestartButton already bound via BindWidgetOptional, binding click event..."));
        // 先移除可能存在的旧绑定，避免重复
        RestartButton->OnClicked.RemoveDynamic(this, &ULevelCompleteWidget::HandleRestartButtonClicked);
        RestartButton->OnClicked.AddDynamic(this, &ULevelCompleteWidget::HandleRestartButtonClicked);
        UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Click event bound to existing RestartButton"));
        ConfigureButtonForClicking(RestartButton);
        return;
    }

    // 尝试通过名称查找按钮
    UWidget* FoundWidget = GetWidgetFromName(FName("RestartButton"));
    if (FoundWidget)
    {
        UButton* FoundButton = Cast<UButton>(FoundWidget);
        if (FoundButton)
        {
            RestartButton = FoundButton;
            RestartButton->OnClicked.AddDynamic(this, &ULevelCompleteWidget::HandleRestartButtonClicked);
            ConfigureButtonForClicking(RestartButton);
            UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: RestartButton found by name and bound!"));
            return;
        }
    }

    // 如果通过名称找不到，尝试遍历所有子控件
    UE_LOG(LogTemp, Warning, TEXT("LevelCompleteWidget: RestartButton not found by name, searching in children..."));

    TArray<UWidget*> AllChildren;
    WidgetTree->GetAllWidgets(AllChildren);

    for (UWidget* Child : AllChildren)
    {
        UButton* Button = Cast<UButton>(Child);
        if (Button)
        {
            // 找到第一个按钮就绑定
            RestartButton = Button;
            RestartButton->OnClicked.AddDynamic(this, &ULevelCompleteWidget::HandleRestartButtonClicked);
            ConfigureButtonForClicking(RestartButton);
            UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Found and bound button: %s"), *Button->GetName());
            return;
        }
    }

    UE_LOG(LogTemp, Error, TEXT("LevelCompleteWidget: Could not find any button to bind!"));
}

void ULevelCompleteWidget::ConfigureButtonForClicking(UButton* Button)
{
    if (!Button)
    {
        return;
    }

    // 确保按钮可见且可交互
    Button->SetVisibility(ESlateVisibility::Visible);
    Button->SetIsEnabled(true);

    // 确保按钮可以接收点击
    Button->SetClickMethod(EButtonClickMethod::MouseDown);

    // 设置按钮的 Render Transform 为默认（防止有奇怪的变换影响点击区域）
    Button->SetRenderTransform(FWidgetTransform());

    UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget: Button configured - Visibility=%d, IsEnabled=%d, ClickMethod=%d"),
        (int32)Button->GetVisibility(), Button->GetIsEnabled() ? 1 : 0, (int32)Button->GetClickMethod());
}
