#include "Features/Replays/PendingReplayLauncher.hpp"

#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <paper2_scotland2/shared/string_convert.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem, PendingReplayLauncher);

namespace ScoreSaber::ReplaySystem
{
    void PendingReplayLauncher::ctor(
        PendingReplayLaunchService* pendingReplayLaunchService,
        ReplayLoader* replayLoader,
        Features::Players::Services::GameSessionService* gameSessionService,
        GlobalNamespace::GameScenesManager* gameScenesManager)
    {
        INVOKE_CTOR();
        _pendingReplayLaunchService = pendingReplayLaunchService;
        _replayLoader = replayLoader;
        _gameSessionService = gameSessionService;
        _gameScenesManager = gameScenesManager;
    }

    void PendingReplayLauncher::HandleStandardLevelFinished(
        GlobalNamespace::StandardLevelScenesTransitionSetupDataSO* transition,
        GlobalNamespace::LevelCompletionResults* results)
    {
        (void)transition;
        (void)results;
        if (!_pendingReplayLaunchService)
        {
            return;
        }

        auto pending = _pendingReplayLaunchService->TryTake();
        if (!pending)
        {
            return;
        }

        LaunchAfterReturnToMenu(std::move(pending));
    }

    void PendingReplayLauncher::LaunchAfterReturnToMenu(std::shared_ptr<PendingReplayLaunch> pending)
    {
        SafePtr<PendingReplayLauncher> self(this);
        Utils::Async::After(0.05f, [self, sharedPending = std::move(pending)]() {
            if (self)
            {
                self->TryLaunchWhenReady(sharedPending, 200);
            }
        });
    }

    void PendingReplayLauncher::TryLaunchWhenReady(std::shared_ptr<PendingReplayLaunch> pending, int attemptsRemaining)
    {
        if (!_replayLoader || !pending || !pending->replayFile || !pending->beatmapLevel)
        {
            return;
        }

        if (_gameScenesManager && _gameScenesManager->get_isInTransition())
        {
            if (attemptsRemaining <= 0)
            {
                WARN("Timed out waiting for scene transition before launching pause replay");
                return;
            }
            SafePtr<PendingReplayLauncher> self(this);
            Utils::Async::After(0.05f, [self, sharedPending = std::move(pending), nextAttempts = attemptsRemaining - 1]() {
                if (self)
                {
                    self->TryLaunchWhenReady(sharedPending, nextAttempts);
                }
            });
            return;
        }

        try
        {
            std::string playerName = "Local Player";
            if (_gameSessionService)
            {
                auto session = _gameSessionService->GetGameSession();
                if (session.has_value() && !session->playerName.empty())
                {
                    playerName = session->playerName;
                }
            }

            _replayLoader->Load(
                pending->replayFile,
                pending->beatmapLevel.ptr(),
                *pending->beatmapKey,
                pending->modifiers,
                Paper::StringConvert::from_utf8(playerName));
        }
        catch (const std::exception& ex)
        {
            ERROR("Failed to launch in-memory pause replay: {}", ex.what());
        }
    }
}
