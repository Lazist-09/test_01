// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EnemyHealthWidget.generated.h"

UCLASS()
class TEST_01_API UEnemyHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UEnemyHealthWidget(const FObjectInitializer& ObjectInitializer);
    // 设置血量百分比（0.0 - 1.0）
    UFUNCTION(BlueprintCallable, Category = "Health")
    void SetHealthPercent(float Percent);

    // 设置血量数值显示
    UFUNCTION(BlueprintCallable, Category = "Health")
    void SetHealthText(float CurrentHealth, float MaxHealth);

    // 设置血量条颜色
    UFUNCTION(BlueprintCallable, Category = "Health")
    void SetHealthBarColor(FLinearColor Color);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    // 血量条进度（绑定到UMG的Progress Bar）
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    class UProgressBar* HealthProgressBar;

    // 血量文字（绑定到UMG的Text Block）
    UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
    class UTextBlock* HealthTextBlock;

    // 当前血量百分比
    UPROPERTY(BlueprintReadOnly, Category = "Health")
    float CurrentHealthPercent;

    // 目标血量百分比（用于平滑动画）
    UPROPERTY(BlueprintReadOnly, Category = "Health")
    float TargetHealthPercent;

    // 动画速度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float AnimationSpeed;

    // 满血颜色
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
    FLinearColor FullHealthColor;

    // 低血量颜色
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
    FLinearColor LowHealthColor;

    // 低血量阈值
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
    float LowHealthThreshold;
};
