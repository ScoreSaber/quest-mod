#pragma once
#include <System/Object.hpp>

#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Replays/PendingReplayLaunchService.hpp"
#include "Features/Replays/ReplayLoader.hpp"

#include <GlobalNamespace/GameScenesManager.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <GlobalNamespace/StandardLevelScenesTransitionSetupData.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem, PendingReplayLauncher, System::Object)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::PendingReplayLaunchService*, _pendingReplayLaunchService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayLoader*, _replayLoader);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::GameScenesManager>, _gameScenesManager);

    DECLARE_CTOR(
        ctor,
        ScoreSaber::ReplaySystem::PendingReplayLaunchService* pendingReplayLaunchService,
        ScoreSaber::ReplaySystem::ReplayLoader* replayLoader,
        ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
        GlobalNamespace::GameScenesManager* gameScenesManager);

  public:
    void HandleStandardLevelFinished(
        GlobalNamespace::StandardLevelScenesTransitionSetupData* transition,
        GlobalNamespace::LevelCompletionResults* results);

  private:
    void LaunchAfterReturnToMenu(std::shared_ptr<PendingReplayLaunch> pending);
    void TryLaunchWhenReady(std::shared_ptr<PendingReplayLaunch> pending, int attemptsRemaining);
};
