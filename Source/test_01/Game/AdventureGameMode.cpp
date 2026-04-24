// Copyright Epic Games, Inc. All Rights Reserved.

#include "AdventureGameMode.h"
#include "../Characters/AdventureCharacter.h"
#include "AdventurePlayerController.h"
#include "../Enemies/BaseEnemy.h"
#include "../UI/AdventureHUD.h"
#include "../UI/LevelCompleteWidget.h"
#include "Kismet/GameplayStatics.h"

AAdventureGameMode::AAdventureGameMode()
{
    CurrentGameState = EGameState::Waiting;

    DefaultPawnClass = AAdventureCharacter::StaticClass();
    PlayerControllerClass = AAdventurePlayerController::StaticClass();
    HUDClass = AAdventureHUD::StaticClass();
    
    // 启用Tick
    PrimaryActorTick.bCanEverTick = true;
}

void AAdventureGameMode::BeginPlay()
{
    Super::BeginPlay();

    StartGame();
}

void AAdventureGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (CurrentGameState == EGameState::Playing)
    {
        ElapsedTime += DeltaTime;
        
        // 每5秒输出一次时间日志，用于调试
        static float LastLogTime = 0.0f;
        if (ElapsedTime - LastLogTime >= 5.0f)
        {
            UE_LOG(LogTemp, Log, TEXT("GameMode: ElapsedTime = %.2f seconds"), ElapsedTime);
            LastLogTime = ElapsedTime;
        }

        CheckWinCondition();
        CheckLoseCondition();
    }
}

void AAdventureGameMode::StartGame()
{
    CurrentGameState = EGameState::Playing;
    EnemiesKilled = 0;
    TotalScore = 0;
    ElapsedTime = 0.0f;

    CleanupLevel();
    SpawnEnemies();

    OnGameStarted.Broadcast();
}

void AAdventureGameMode::PauseGame()
{
    if (CurrentGameState == EGameState::Playing)
    {
        CurrentGameState = EGameState::Paused;
        UGameplayStatics::SetGamePaused(GetWorld(), true);
    }
}

void AAdventureGameMode::ResumeGame()
{
    if (CurrentGameState == EGameState::Paused)
    {
        CurrentGameState = EGameState::Playing;
        UGameplayStatics::SetGamePaused(GetWorld(), false);
    }
}

void AAdventureGameMode::EndGame(bool bSuccess)
{
    CurrentGameState = bSuccess ? EGameState::Completed : EGameState::Failed;

    if (bSuccess)
    {
        OnGameCompleted.Broadcast();
    }
    else
    {
        OnGameFailed.Broadcast();
    }
}

void AAdventureGameMode::RestartGame()
{
    UGameplayStatics::OpenLevel(GetWorld(), FName(*GetWorld()->GetMapName()));
}

void AAdventureGameMode::OnEnemyDefeated(AActor* DefeatedEnemy)
{
    EnemiesKilled++;
    AddScore(100);

    OnEnemyKilled.Broadcast(EnemiesKilled, LevelConfig.RequiredKills);

    CheckWinCondition();
}

void AAdventureGameMode::AddScore(int32 Points)
{
    TotalScore += Points;
}

void AAdventureGameMode::OnPlayerReachedGoal()
{
    if (CurrentGameState == EGameState::Playing)
    {
        bPlayerReachedGoal = true;
        UE_LOG(LogTemp, Log, TEXT("Player reached goal! Game time: %.2f seconds"), ElapsedTime);
        
        // 显示成功界面
        if (LevelCompleteWidgetClass)
        {
            ULevelCompleteWidget* LevelCompleteWidget = CreateWidget<ULevelCompleteWidget>(GetWorld(), LevelCompleteWidgetClass);
            if (LevelCompleteWidget)
            {
                // 使用高ZOrder确保在通知消息之上
                LevelCompleteWidget->AddToViewport(200);
                LevelCompleteWidget->ShowLevelComplete(ElapsedTime);
                UE_LOG(LogTemp, Log, TEXT("LevelCompleteWidget added to viewport with ZOrder=200"));
            }
        }
        
        // 结束游戏
        EndGame(true);
    }
}

void AAdventureGameMode::OnPlayerLeftGoal()
{
    bPlayerReachedGoal = false;
}

float AAdventureGameMode::GetRemainingTime() const
{
    if (!LevelConfig.bUseTimeLimit)
    {
        return -1.0f;
    }

    return FMath::Max(0.0f, LevelConfig.TimeLimit - ElapsedTime);
}

float AAdventureGameMode::GetProgressPercent() const
{
    if (LevelConfig.RequiredKills <= 0)
    {
        return 0.0f;
    }

    return FMath::Clamp((float)EnemiesKilled / (float)LevelConfig.RequiredKills, 0.0f, 1.0f);
}

void AAdventureGameMode::CheckWinCondition()
{
    if (CurrentGameState != EGameState::Playing)
    {
        return;
    }

    // 检查是否到达终点
    if (bPlayerReachedGoal)
    {
        EndGame(true);
    }
}

void AAdventureGameMode::CheckLoseCondition()
{
    if (CurrentGameState != EGameState::Playing)
    {
        return;
    }

    if (LevelConfig.bUseTimeLimit && ElapsedTime >= LevelConfig.TimeLimit)
    {
        EndGame(false);
    }

    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        AAdventureCharacter* PlayerCharacter = Cast<AAdventureCharacter>(PlayerController->GetPawn());
        if (PlayerCharacter)
        {
        }
    }
}

void AAdventureGameMode::SpawnEnemies()
{
}

void AAdventureGameMode::CleanupLevel()
{
    // 只销毁游戏运行时生成的敌人，保留编辑器中放置的敌人
    for (AActor* Enemy : SpawnedEnemies)
    {
        if (IsValid(Enemy))
        {
            Enemy->Destroy();
        }
    }

    SpawnedEnemies.Empty();
}
