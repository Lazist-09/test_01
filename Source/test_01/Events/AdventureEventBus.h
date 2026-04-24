// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "AdventureEventBus.generated.h"

// 事件类型枚举
UENUM(BlueprintType)
enum class EAdventureEventType : uint8
{
    None                    UMETA(DisplayName = "None"),
    
    // 玩家相关事件
    PlayerHealthChanged     UMETA(DisplayName = "Player Health Changed"),
    PlayerDied              UMETA(DisplayName = "Player Died"),
    PlayerRespawned         UMETA(DisplayName = "Player Respawned"),
    PlayerTransformed       UMETA(DisplayName = "Player Transformed"),
    
    // 交互事件
    InteractionStarted      UMETA(DisplayName = "Interaction Started"),
    InteractionCompleted    UMETA(DisplayName = "Interaction Completed"),
    InteractionFailed       UMETA(DisplayName = "Interaction Failed"),
    
    // 战斗事件
    EnemyKilled             UMETA(DisplayName = "Enemy Killed"),
    DamageDealt             UMETA(DisplayName = "Damage Dealt"),
    DamageTaken             UMETA(DisplayName = "Damage Taken"),
    
    // 物品/技能事件
    ItemCollected           UMETA(DisplayName = "Item Collected"),
    SkillActivated          UMETA(DisplayName = "Skill Activated"),
    SkillCooldownStarted    UMETA(DisplayName = "Skill Cooldown Started"),
    SkillCooldownFinished   UMETA(DisplayName = "Skill Cooldown Finished"),
    
    // 关卡事件
    LevelStarted            UMETA(DisplayName = "Level Started"),
    LevelCompleted          UMETA(DisplayName = "Level Completed"),
    CheckpointReached       UMETA(DisplayName = "Checkpoint Reached"),
    
    // 通知事件
    ShowNotification        UMETA(DisplayName = "Show Notification"),
    HideNotification        UMETA(DisplayName = "Hide Notification"),
    
    // 游戏状态事件
    GamePaused              UMETA(DisplayName = "Game Paused"),
    GameResumed             UMETA(DisplayName = "Game Resumed"),
    GameOver                UMETA(DisplayName = "Game Over"),
    
    // 其他
    Custom                  UMETA(DisplayName = "Custom")
};

// 事件数据基类
USTRUCT(BlueprintType)
struct FAdventureEventData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    EAdventureEventType EventType;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    FString EventName;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    FString Description;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    float Timestamp;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    TWeakObjectPtr<AActor> Instigator;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    TWeakObjectPtr<AActor> Target;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    float FloatValue;

    UPROPERTY(BlueprintReadWrite, Category = "Event")
    int32 IntValue;

    FAdventureEventData()
        : EventType(EAdventureEventType::None)
        , EventName(TEXT(""))
        , Description(TEXT(""))
        , Timestamp(0.0f)
        , FloatValue(0.0f)
        , IntValue(0)
    {
    }

    static FAdventureEventData Create(EAdventureEventType Type, const FString& Desc = TEXT(""))
    {
        FAdventureEventData Data;
        Data.EventType = Type;
        Data.Description = Desc;
        Data.Timestamp = FPlatformTime::Seconds();
        return Data;
    }
};

// 通知事件专用数据
USTRUCT(BlueprintType)
struct FNotificationEventData : public FAdventureEventData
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

    FNotificationEventData()
        : DisplayDuration(3.0f)
        , BackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f))
        , TextColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f))
    {
        EventType = EAdventureEventType::ShowNotification;
    }

    static FNotificationEventData Create(const FText& Msg, float Duration = 3.0f)
    {
        FNotificationEventData Data;
        Data.Message = Msg;
        Data.DisplayDuration = Duration;
        Data.Description = Msg.ToString();
        Data.Timestamp = FPlatformTime::Seconds();
        return Data;
    }
};

// 事件委托声明
UDELEGATE(BlueprintAuthorityOnly)
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnAdventureEvent, const FAdventureEventData&, EventData);

UDELEGATE(BlueprintAuthorityOnly)
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnNotificationEvent, const FNotificationEventData&, EventData);

// 事件总线 - 单例模式管理全局事件
UCLASS()
class TEST_01_API UAdventureEventBus : public UObject
{
    GENERATED_BODY()

public:
    // 获取事件总线实例
    UFUNCTION(BlueprintPure, Category = "Event Bus", meta = (WorldContext = "WorldContextObject"))
    static UAdventureEventBus* Get(const UObject* WorldContextObject);

    // 初始化事件总线
    void Initialize(UWorld* InWorld);

    // 清理事件总线
    void Shutdown();

    // 注册事件监听
    UFUNCTION(BlueprintCallable, Category = "Event Bus")
    void RegisterListener(EAdventureEventType EventType, const FOnAdventureEvent& Callback);

    // 注销事件监听
    UFUNCTION(BlueprintCallable, Category = "Event Bus")
    void UnregisterListener(EAdventureEventType EventType, const FOnAdventureEvent& Callback);

    // 触发事件
    UFUNCTION(BlueprintCallable, Category = "Event Bus")
    void TriggerEvent(const FAdventureEventData& EventData);

    // 触发通知事件（便捷方法）
    UFUNCTION(BlueprintCallable, Category = "Event Bus")
    void ShowNotification(const FText& Message, float Duration = 3.0f);

    // 触发特定类型事件（便捷方法）
    UFUNCTION(BlueprintCallable, Category = "Event Bus")
    void TriggerEventByType(EAdventureEventType EventType, const FString& Description = TEXT(""));

    // C++ 风格的事件委托（非动态，性能更好）
    FSimpleMulticastDelegate OnPlayerHealthChanged;
    FSimpleMulticastDelegate OnPlayerDied;
    FSimpleMulticastDelegate OnEnemyKilled;
    FSimpleMulticastDelegate OnNotificationRequested;

    // 广播通知事件（C++）
    void BroadcastNotification(const FNotificationEventData& Data);

private:
    // 世界引用
    UPROPERTY()
    TWeakObjectPtr<UWorld> WorldPtr;

    // 事件监听器映射
    TMap<EAdventureEventType, TArray<FOnAdventureEvent>> EventListeners;

    // 通知事件专用监听器
    TArray<FOnNotificationEvent> NotificationListeners;

    // 确保线程安全
    FCriticalSection EventLock;

    // 缓存的事件（用于延迟处理）
    TArray<FAdventureEventData> PendingEvents;

    // 处理待处理事件
    void ProcessPendingEvents();
};
