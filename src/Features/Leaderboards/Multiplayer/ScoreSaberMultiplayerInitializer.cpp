#include "Features/Leaderboards/Multiplayer/ScoreSaberMultiplayerInitializer.hpp"

#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include <custom-types/shared/delegate.hpp>
#include <functional>

using namespace GlobalNamespace;

DEFINE_TYPE(ScoreSaber::UI::Multiplayer, ScoreSaberMultiplayerInitializer);

namespace ScoreSaber::UI::Multiplayer
{
    void ScoreSaberMultiplayerInitializer::ctor(GameServerLobbyFlowCoordinator* gameServerLobbyFlowCoordinator,
                                                ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService)
    {
        _gameServerLobbyFlowCoordinator = gameServerLobbyFlowCoordinator;
        _gameSessionService = gameSessionService;
    }

    void ScoreSaberMultiplayerInitializer::Initialize()
    {
        didSetupDelegate = { &ScoreSaberMultiplayerInitializer::GameServerLobbyFlowCoordinator_didSetupEvent, this };
        didFinishDelegate = { &ScoreSaberMultiplayerInitializer::GameServerLobbyFlowCoordinator_didFinishEvent, this };

        _gameServerLobbyFlowCoordinator->___didSetupEvent += didSetupDelegate;
        _gameServerLobbyFlowCoordinator->___didFinishEvent += didFinishDelegate;
    }

    void ScoreSaberMultiplayerInitializer::Dispose()
    {
        if(_gameServerLobbyFlowCoordinator) {
            _gameServerLobbyFlowCoordinator->___didSetupEvent -= didSetupDelegate;
            _gameServerLobbyFlowCoordinator->___didFinishEvent -= didFinishDelegate;
        }
    }

    void ScoreSaberMultiplayerInitializer::GameServerLobbyFlowCoordinator_didSetupEvent()
    {
        _gameSessionService->EnsureAuthenticated(false, [](ScoreSaber::Features::Players::Services::GameSessionService::LoginStatus loginStatus) {});
        Other::ScoreSaberLeaderboardView::AllowReplayWatching(false);
    }

    void ScoreSaberMultiplayerInitializer::GameServerLobbyFlowCoordinator_didFinishEvent()
    {
        Other::ScoreSaberLeaderboardView::AllowReplayWatching(true);
    }
} // namespace ScoreSaber::UI::Multiplayer
