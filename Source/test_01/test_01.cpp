// Copyright Epic Games, Inc. All Rights Reserved.

#include "test_01.h"
#include "Modules/ModuleManager.h"
#include "Utils/AdventureLog.h"

class Ftest_01Module : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        FAdventureLog::Initialize();
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(Ftest_01Module, test_01, "test_01");
