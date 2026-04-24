// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventureEventBus.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

// 静态实例映射（按世界存储）
static TMap<TWeakObjectPtr<UWorld>, UAdventureEventBus*> EventBusInstances;

UAdventureEventBus* UAdventureEventBus::Get(const UObject* WorldContextObject)
{
    if (!WorldContextObject)
    {
        return nullptr;
    }

    UWorld* World = WorldContextObject->GetWorld();
    if (!World)
    {
        return nullptr;
    }

    // 查找现有实例
    TWeakObjectPtr<UWorld> WorldKey(World);
    if (UAdventureEventBus** ExistingBus = EventBusInstances.Find(WorldKey))
    {
        if (*ExistingBus)
        {
            return *ExistingBus;
        }
    }

    // 创建新实例
    UAdventureEventBus* NewBus = NewObject<UAdventureEventBus>(World);
    NewBus->Initialize(World);
    EventBusInstances.Add(WorldKey, NewBus);

    return NewBus;
}

void UAdventureEventBus::Initialize(UWorld* InWorld)
{
    WorldPtr = InWorld;
    UE_LOG(LogTemp, Log, TEXT("AdventureEventBus initialized for world: %s"), *InWorld->GetName());
}

void UAdventureEventBus::Shutdown()
{
    FScopeLock Lock(&EventLock);
    
    EventListeners.Empty();
    NotificationListeners.Empty();
    PendingEvents.Empty();
    
    // 从映射中移除
    if (WorldPtr.IsValid())
    {
        EventBusInstances.Remove(WorldPtr.Get());
    }
    
    WorldPtr.Reset();
    
    UE_LOG(LogTemp, Log, TEXT("AdventureEventBus shutdown"));
}

void UAdventureEventBus::RegisterListener(EAdventureEventType EventType, const FOnAdventureEvent& Callback)
{
    FScopeLock Lock(&EventLock);
    
    if (!Callback.IsBound())
    {
        UE_LOG(LogTemp, Warning, TEXT("Attempted to register null callback for event type: %d"), (int32)EventType);
        return;
    }

    EventListeners.FindOrAdd(EventType).Add(Callback);
    UE_LOG(LogTemp, Verbose, TEXT("Registered listener for event type: %d"), (int32)EventType);
}

void UAdventureEventBus::UnregisterListener(EAdventureEventType EventType, const FOnAdventureEvent& Callback)
{
    FScopeLock Lock(&EventLock);
    
    if (TArray<FOnAdventureEvent>* Listeners = EventListeners.Find(EventType))
    {
        Listeners->Remove(Callback);
        UE_LOG(LogTemp, Verbose, TEXT("Unregistered listener for event type: %d"), (int32)EventType);
    }
}

void UAdventureEventBus::TriggerEvent(const FAdventureEventData& EventData)
{
    FScopeLock Lock(&EventLock);
    
    UE_LOG(LogTemp, Verbose, TEXT("Triggering event type: %d, Description: %s"), 
        (int32)EventData.EventType, *EventData.Description);

    // 广播给特定类型监听器
    if (const TArray<FOnAdventureEvent>* Listeners = EventListeners.Find(EventData.EventType))
    {
        for (const FOnAdventureEvent& Listener : *Listeners)
        {
            if (Listener.IsBound())
            {
                Listener.Execute(EventData);
            }
        }
    }

    // 广播给通配符监听器（监听所有事件）
    if (const TArray<FOnAdventureEvent>* WildcardListeners = EventListeners.Find(EAdventureEventType::None))
    {
        for (const FOnAdventureEvent& Listener : *WildcardListeners)
        {
            if (Listener.IsBound())
            {
                Listener.Execute(EventData);
            }
        }
    }

    // 触发C++委托
    switch (EventData.EventType)
    {
    case EAdventureEventType::PlayerHealthChanged:
        OnPlayerHealthChanged.Broadcast();
        break;
    case EAdventureEventType::PlayerDied:
        OnPlayerDied.Broadcast();
        break;
    case EAdventureEventType::EnemyKilled:
        OnEnemyKilled.Broadcast();
        break;
    case EAdventureEventType::ShowNotification:
        OnNotificationRequested.Broadcast();
        break;
    default:
        break;
    }
}

void UAdventureEventBus::ShowNotification(const FText& Message, float Duration)
{
    FNotificationEventData Data = FNotificationEventData::Create(Message, Duration);
    BroadcastNotification(Data);
}

void UAdventureEventBus::TriggerEventByType(EAdventureEventType EventType, const FString& Description)
{
    FAdventureEventData Data = FAdventureEventData::Create(EventType, Description);
    TriggerEvent(Data);
}

void UAdventureEventBus::BroadcastNotification(const FNotificationEventData& Data)
{
    FScopeLock Lock(&EventLock);
    
    // 广播给通知监听器
    for (const FOnNotificationEvent& Listener : NotificationListeners)
    {
        if (Listener.IsBound())
        {
            Listener.Execute(Data);
        }
    }

    // 同时作为通用事件触发
    FAdventureEventData BaseData = Data;
    TriggerEvent(BaseData);
}
