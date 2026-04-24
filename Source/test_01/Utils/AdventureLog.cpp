// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventureLog.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

// 定义日志分类
DEFINE_LOG_CATEGORY(LogAdventure);
DEFINE_LOG_CATEGORY(LogAdventureCharacter);
DEFINE_LOG_CATEGORY(LogAdventureInteraction);
DEFINE_LOG_CATEGORY(LogAdventureCombat);
DEFINE_LOG_CATEGORY(LogAdventureTransformation);

bool FAdventureLog::bShowLogsInEditor = true;
bool FAdventureLog::bShowDebugDraws = false;

void FAdventureLog::Initialize()
{
    UE_LOG(LogAdventure, Log, TEXT("=== Adventure Log System Initialized ==="));
    UE_LOG(LogAdventure, Log, TEXT("Log Categories:"));
    UE_LOG(LogAdventure, Log, TEXT("  - LogAdventureCharacter"));
    UE_LOG(LogAdventure, Log, TEXT("  - LogAdventureInteraction"));
    UE_LOG(LogAdventure, Log, TEXT("  - LogAdventureCombat"));
    UE_LOG(LogAdventure, Log, TEXT("  - LogAdventureTransformation"));
}

void FAdventureLog::Log(EAdventureLogLevel Level, const FString& Category, const FString& Message)
{
    if (!bShowLogsInEditor) return;
    
    FString FormattedMessage = FString::Printf(TEXT("[%s] %s"), *Category, *Message);
    
    switch (Level)
    {
    case EAdventureLogLevel::Debug:
        UE_LOG(LogAdventure, VeryVerbose, TEXT("%s"), *FormattedMessage);
        break;
    case EAdventureLogLevel::Info:
        UE_LOG(LogAdventure, Log, TEXT("%s"), *FormattedMessage);
        break;
    case EAdventureLogLevel::Warning:
        UE_LOG(LogAdventure, Warning, TEXT("%s"), *FormattedMessage);
        break;
    case EAdventureLogLevel::Error:
        UE_LOG(LogAdventure, Error, TEXT("%s"), *FormattedMessage);
        break;
    case EAdventureLogLevel::Critical:
        UE_LOG(LogAdventure, Fatal, TEXT("%s"), *FormattedMessage);
        break;
    }
}

void FAdventureLog::Log(EAdventureLogLevel Level, const FString& Category, const FString& Message, const FString& Context)
{
    FString FullMessage = FString::Printf(TEXT("%s | Context: %s"), *Message, *Context);
    Log(Level, Category, FullMessage);
}

void FAdventureLog::LogCharacter(EAdventureLogLevel Level, const FString& Message)
{
    if (!bShowLogsInEditor) return;
    
    switch (Level)
    {
    case EAdventureLogLevel::Debug:
        UE_LOG(LogAdventureCharacter, VeryVerbose, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Info:
        UE_LOG(LogAdventureCharacter, Log, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Warning:
        UE_LOG(LogAdventureCharacter, Warning, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Error:
        UE_LOG(LogAdventureCharacter, Error, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Critical:
        UE_LOG(LogAdventureCharacter, Fatal, TEXT("%s"), *Message);
        break;
    }
}

void FAdventureLog::LogCharacter(EAdventureLogLevel Level, const FString& Message, AActor* Actor)
{
    FString Context = Actor ? FString::Printf(TEXT("Actor: %s"), *Actor->GetName()) : TEXT("Actor: NULL");
    FString FullMessage = FString::Printf(TEXT("%s | %s"), *Message, *Context);
    LogCharacter(Level, FullMessage);
}

void FAdventureLog::LogInteraction(EAdventureLogLevel Level, const FString& Message)
{
    if (!bShowLogsInEditor) return;
    
    switch (Level)
    {
    case EAdventureLogLevel::Debug:
        UE_LOG(LogAdventureInteraction, VeryVerbose, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Info:
        UE_LOG(LogAdventureInteraction, Log, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Warning:
        UE_LOG(LogAdventureInteraction, Warning, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Error:
        UE_LOG(LogAdventureInteraction, Error, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Critical:
        UE_LOG(LogAdventureInteraction, Fatal, TEXT("%s"), *Message);
        break;
    }
}

void FAdventureLog::LogInteraction(EAdventureLogLevel Level, const FString& Message, AActor* Actor)
{
    FString Context = Actor ? FString::Printf(TEXT("Actor: %s"), *Actor->GetName()) : TEXT("Actor: NULL");
    FString FullMessage = FString::Printf(TEXT("%s | %s"), *Message, *Context);
    LogInteraction(Level, FullMessage);
}

void FAdventureLog::LogCombat(EAdventureLogLevel Level, const FString& Message)
{
    if (!bShowLogsInEditor) return;
    
    switch (Level)
    {
    case EAdventureLogLevel::Debug:
        UE_LOG(LogAdventureCombat, VeryVerbose, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Info:
        UE_LOG(LogAdventureCombat, Log, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Warning:
        UE_LOG(LogAdventureCombat, Warning, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Error:
        UE_LOG(LogAdventureCombat, Error, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Critical:
        UE_LOG(LogAdventureCombat, Fatal, TEXT("%s"), *Message);
        break;
    }
}

void FAdventureLog::LogCombat(EAdventureLogLevel Level, const FString& Message, AActor* Actor)
{
    FString Context = Actor ? FString::Printf(TEXT("Actor: %s"), *Actor->GetName()) : TEXT("Actor: NULL");
    FString FullMessage = FString::Printf(TEXT("%s | %s"), *Message, *Context);
    LogCombat(Level, FullMessage);
}

void FAdventureLog::LogTransformation(EAdventureLogLevel Level, const FString& Message)
{
    if (!bShowLogsInEditor) return;
    
    switch (Level)
    {
    case EAdventureLogLevel::Debug:
        UE_LOG(LogAdventureTransformation, VeryVerbose, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Info:
        UE_LOG(LogAdventureTransformation, Log, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Warning:
        UE_LOG(LogAdventureTransformation, Warning, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Error:
        UE_LOG(LogAdventureTransformation, Error, TEXT("%s"), *Message);
        break;
    case EAdventureLogLevel::Critical:
        UE_LOG(LogAdventureTransformation, Fatal, TEXT("%s"), *Message);
        break;
    }
}

void FAdventureLog::LogTransformation(EAdventureLogLevel Level, const FString& Message, AActor* Actor)
{
    FString Context = Actor ? FString::Printf(TEXT("Actor: %s"), *Actor->GetName()) : TEXT("Actor: NULL");
    FString FullMessage = FString::Printf(TEXT("%s | %s"), *Message, *Context);
    LogTransformation(Level, FullMessage);
}

void FAdventureLog::DrawDebugSphere(UWorld* World, FVector Location, float Radius, FColor Color, float Duration)
{
    if (!bShowDebugDraws || !World) return;
    ::DrawDebugSphere(World, Location, Radius, 16, Color, false, Duration);
}

void FAdventureLog::DrawDebugLine(UWorld* World, FVector Start, FVector End, FColor Color, float Duration)
{
    if (!bShowDebugDraws || !World) return;
    ::DrawDebugLine(World, Start, End, Color, false, Duration);
}

void FAdventureLog::DrawDebugText(UWorld* World, FString Text, FVector Location, FColor Color, float Duration)
{
    if (!bShowDebugDraws || !World) return;
    ::DrawDebugString(World, Location, Text, nullptr, Color, Duration);
}

FAdventureFunctionTracer::FAdventureFunctionTracer(const FString& InFunctionName, const FString& InCategory)
    : FunctionName(InFunctionName)
    , Category(InCategory)
    , StartTime(FPlatformTime::Seconds())
{
    FString Message = FString::Printf(TEXT(">>> ENTER: %s"), *FunctionName);
    FAdventureLog::Log(EAdventureLogLevel::Debug, Category, Message);
}

FAdventureFunctionTracer::~FAdventureFunctionTracer()
{
    double EndTime = FPlatformTime::Seconds();
    double Duration = (EndTime - StartTime) * 1000.0f;
    FString Message = FString::Printf(TEXT("<<< EXIT: %s [%.2f ms]"), *FunctionName, Duration);
    FAdventureLog::Log(EAdventureLogLevel::Debug, Category, Message);
}
