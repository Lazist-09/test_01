// Copyright Epic Games, Inc. All Rights Reserved.

#include "EnemyHealthWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

UEnemyHealthWidget::UEnemyHealthWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    CurrentHealthPercent = 1.0f;
    TargetHealthPercent = 1.0f;
    AnimationSpeed = 10.0f;
    LowHealthThreshold = 0.3f;
    FullHealthColor = FLinearColor(0.0f, 0.8f, 0.0f, 1.0f);  // 绿色
    LowHealthColor = FLinearColor(0.8f, 0.0f, 0.0f, 1.0f);   // 红色
}

void UEnemyHealthWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 初始化血量条
    if (HealthProgressBar)
    {
        HealthProgressBar->SetPercent(1.0f);
        HealthProgressBar->SetFillColorAndOpacity(FullHealthColor);
    }

    // 初始化文字
    if (HealthTextBlock)
    {
        HealthTextBlock->SetText(FText::FromString(TEXT("100 / 100")));
    }
}

void UEnemyHealthWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 平滑动画
    if (FMath::Abs(CurrentHealthPercent - TargetHealthPercent) > KINDA_SMALL_NUMBER)
    {
        CurrentHealthPercent = FMath::Lerp(CurrentHealthPercent, TargetHealthPercent, AnimationSpeed * InDeltaTime);
        
        if (HealthProgressBar)
        {
            HealthProgressBar->SetPercent(CurrentHealthPercent);
        }
    }
}

void UEnemyHealthWidget::SetHealthPercent(float Percent)
{
    TargetHealthPercent = FMath::Clamp(Percent, 0.0f, 1.0f);
    
    // 更新颜色
    FLinearColor NewColor = (TargetHealthPercent > LowHealthThreshold) ? FullHealthColor : LowHealthColor;
    SetHealthBarColor(NewColor);
}

void UEnemyHealthWidget::SetHealthText(float CurrentHealth, float MaxHealth)
{
    if (HealthTextBlock)
    {
        FString HealthString = FString::Printf(TEXT("%.0f / %.0f"), CurrentHealth, MaxHealth);
        HealthTextBlock->SetText(FText::FromString(HealthString));
    }
}

void UEnemyHealthWidget::SetHealthBarColor(FLinearColor Color)
{
    if (HealthProgressBar)
    {
        HealthProgressBar->SetFillColorAndOpacity(Color);
    }
}
