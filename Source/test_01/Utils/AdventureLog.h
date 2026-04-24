// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

// 定义日志分类
DECLARE_LOG_CATEGORY_EXTERN(LogAdventure, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogAdventureCharacter, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogAdventureInteraction, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogAdventureCombat, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogAdventureTransformation, Log, All);

// 日志级别枚举
UENUM(BlueprintType)
enum class EAdventureLogLevel : uint8
{
    Debug       UMETA(DisplayName = "调试"),
    Info        UMETA(DisplayName = "信息"),
    Warning     UMETA(DisplayName = "警告"),
    Error       UMETA(DisplayName = "错误"),
    Critical    UMETA(DisplayName = "严重")
};

// 日志工具类
class TEST_01_API FAdventureLog
{
public:
    // 初始化日志系统
    static void Initialize();
    
    // 通用日志函数
    static void Log(EAdventureLogLevel Level, const FString& Category, const FString& Message);
    static void Log(EAdventureLogLevel Level, const FString& Category, const FString& Message, const FString& Context);
    
    // 分类日志函数
    static void LogCharacter(EAdventureLogLevel Level, const FString& Message);
    static void LogCharacter(EAdventureLogLevel Level, const FString& Message, AActor* Actor);
    
    static void LogInteraction(EAdventureLogLevel Level, const FString& Message);
    static void LogInteraction(EAdventureLogLevel Level, const FString& Message, AActor* Actor);
    
    static void LogCombat(EAdventureLogLevel Level, const FString& Message);
    static void LogCombat(EAdventureLogLevel Level, const FString& Message, AActor* Actor);
    
    static void LogTransformation(EAdventureLogLevel Level, const FString& Message);
    static void LogTransformation(EAdventureLogLevel Level, const FString& Message, AActor* Actor);
    
    // 调试绘制
    static void DrawDebugSphere(UWorld* World, FVector Location, float Radius, FColor Color, float Duration = 2.0f);
    static void DrawDebugLine(UWorld* World, FVector Start, FVector End, FColor Color, float Duration = 2.0f);
    static void DrawDebugText(UWorld* World, FString Text, FVector Location, FColor Color, float Duration = 2.0f);
    
    // 是否在编辑器中显示日志
    static bool bShowLogsInEditor;
    static bool bShowDebugDraws;
};

// 便捷的宏定义
#define ADVENTURE_LOG(Level, Category, Message) FAdventureLog::Log(Level, Category, Message)
#define ADVENTURE_LOG_CONTEXT(Level, Category, Message, Context) FAdventureLog::Log(Level, Category, Message, Context)

#define ADVENTURE_LOG_CHAR(Level, Message) FAdventureLog::LogCharacter(Level, Message)
#define ADVENTURE_LOG_CHAR_CONTEXT(Level, Message, Actor) FAdventureLog::LogCharacter(Level, Message, Actor)

#define ADVENTURE_LOG_INTERACT(Level, Message) FAdventureLog::LogInteraction(Level, Message)
#define ADVENTURE_LOG_INTERACT_CONTEXT(Level, Message, Actor) FAdventureLog::LogInteraction(Level, Message, Actor)

#define ADVENTURE_LOG_COMBAT(Level, Message) FAdventureLog::LogCombat(Level, Message)
#define ADVENTURE_LOG_COMBAT_CONTEXT(Level, Message, Actor) FAdventureLog::LogCombat(Level, Message, Actor)

#define ADVENTURE_LOG_TRANSFORM(Level, Message) FAdventureLog::LogTransformation(Level, Message)
#define ADVENTURE_LOG_TRANSFORM_CONTEXT(Level, Message, Actor) FAdventureLog::LogTransformation(Level, Message, Actor)

// 函数进入/退出追踪
class TEST_01_API FAdventureFunctionTracer
{
public:
    FAdventureFunctionTracer(const FString& InFunctionName, const FString& InCategory);
    ~FAdventureFunctionTracer();
    
private:
    FString FunctionName;
    FString Category;
    double StartTime;
};

#define ADVENTURE_TRACE_FUNCTION(Category) FAdventureFunctionTracer _Tracer(__FUNCTION__, Category)
