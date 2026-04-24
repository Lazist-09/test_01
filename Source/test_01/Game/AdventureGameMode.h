// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AdventureGameMode.generated.h"

class AAdventureCharacter;
class AAdventurePlayerController;

USTRUCT(BlueprintType)
struct FLevelConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 TotalEnemies = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 RequiredKills = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float TimeLimit = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bUseTimeLimit = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<AActor*> SpawnPoints;
};

UENUM(BlueprintType)
enum class EGameState : uint8
{
    Waiting     UMETA(DisplayName = "等待中"),
    Playing     UMETA(DisplayName = "游戏中"),
    Paused      UMETA(DisplayName = "暂停"),
    Completed   UMETA(DisplayName = "完成"),
    Failed      UMETA(DisplayName = "失败")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameFailed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnemyKilled, int32, TotalKills, int32, RequiredKills);

UCLASS()
class TEST_01_API AAdventureGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AAdventureGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game")
    FLevelConfig LevelConfig;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Classes")
    TSubclassOf<AAdventureCharacter> AdventureCharacterClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Classes")
    TSubclassOf<AAdventurePlayerController> AdventurePlayerControllerClass;

    UPROPERTY(BlueprintReadOnly, Category = "State")
    EGameState CurrentGameState;

    UPROPERTY(BlueprintReadOnly, Category = "Stats")
    int32 EnemiesKilled = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Stats")
    int32 TotalScore = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Stats")
    float ElapsedTime = 0.0f;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnGameStarted OnGameStarted;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnGameCompleted OnGameCompleted;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnGameFailed OnGameFailed;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnEnemyKilled OnEnemyKilled;

    // 终点检测
    UPROPERTY(BlueprintReadOnly, Category = "Goal")
    bool bPlayerReachedGoal = false;

    UFUNCTION(BlueprintCallable, Category = "Goal")
    void OnPlayerReachedGoal();

    UFUNCTION(BlueprintCallable, Category = "Goal")
    void OnPlayerLeftGoal();

    // 成功界面Widget类
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    TSubclassOf<class ULevelCompleteWidget> LevelCompleteWidgetClass;

    UFUNCTION(BlueprintCallable, Category = "Game")
    void StartGame();

    UFUNCTION(BlueprintCallable, Category = "Game")
    void PauseGame();

    UFUNCTION(BlueprintCallable, Category = "Game")
    void ResumeGame();

    UFUNCTION(BlueprintCallable, Category = "Game")
    void EndGame(bool bSuccess);

    UFUNCTION(BlueprintCallable, Category = "Game")
    void RestartGame();

    UFUNCTION(BlueprintCallable, Category = "Game")
    void OnEnemyDefeated(AActor* DefeatedEnemy);

    UFUNCTION(BlueprintCallable, Category = "Game")
    void AddScore(int32 Points);

    UFUNCTION(BlueprintPure, Category = "Game")
    bool IsGameActive() const { return CurrentGameState == EGameState::Playing; }

    UFUNCTION(BlueprintPure, Category = "Game")
    float GetRemainingTime() const;

    UFUNCTION(BlueprintPure, Category = "Game")
    float GetProgressPercent() const;

    UFUNCTION(BlueprintPure, Category = "Game")
    float GetElapsedTime() const { return ElapsedTime; }

protected:
    UPROPERTY()
    TArray<AActor*> SpawnedEnemies;

    UFUNCTION()
    void CheckWinCondition();

    UFUNCTION()
    void CheckLoseCondition();

    UFUNCTION()
    void SpawnEnemies();

    UFUNCTION()
    void CleanupLevel();
};
