#include "Features/Players/Services/LocalPlayerPanelSession.hpp"

#include "Core/Presentation/PlayerPresentation.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <utility>

DEFINE_TYPE(ScoreSaber::Features::Players::Services, LocalPlayerPanelSession);

namespace ScoreSaber::Features::Players::Services
{
    void LocalPlayerPanelSession::ctor(GameSessionService* gameSessionService, PlayerProfileService* playerProfileService)
    {
        INVOKE_CTOR();
        _gameSessionService = gameSessionService;
        _playerProfileService = playerProfileService;
        _currentState = ScoreSaber::Data::LocalPlayerPanelState::Initial();
    }

    ScoreSaber::Data::LocalPlayerPanelState LocalPlayerPanelSession::Load()
    {
        std::optional<ScoreSaber::Data::GameSession> session = _gameSessionService->GetGameSession();
        if (!session.has_value())
        {
            return ScoreSaber::Data::LocalPlayerPanelState::Unavailable();
        }

        std::optional<ScoreSaber::Data::Player> player = _playerProfileService->GetPlayerInfo(session->playerId, false);
        if (!player.has_value())
        {
            return ScoreSaber::Data::LocalPlayerPanelState::Message("Welcome to ScoreSaber! Set a score to create a profile");
        }

        return ScoreSaber::Data::LocalPlayerPanelState::WithPlayer(std::move(player.value()),
                                                                    ScoreSaber::Core::Presentation::PlayerPresentation::UsesWilliumsPanel(session->playerId),
                                                                    ScoreSaber::Core::Presentation::PlayerPresentation::UsesDenyahPanel(session->playerId));
    }

    void LocalPlayerPanelSession::Refresh(std::function<void(ScoreSaber::Data::LocalPlayerPanelState)> finished)
    {
        Publish(ScoreSaber::Data::LocalPlayerPanelState::Loading(_currentState));

        SafePtr<LocalPlayerPanelSession> self(this);
        ScoreSaber::Utils::Async::RunThenMain(
            [self] {
                try
                {
                    return self->Load();
                }
                catch (const std::exception& exception)
                {
                    ERROR("Failed to update local player ranking: {:s}", exception.what());
                    return ScoreSaber::Data::LocalPlayerPanelState::PromptError(ScoreSaber::Data::LocalPlayerPanelState::Initial(), "Failed to update local player ranking", 1.5f);
                }
            },
            [self, finished = std::move(finished)](ScoreSaber::Data::LocalPlayerPanelState state) {
                self->Publish(state);
                if (finished)
                {
                    finished(state);
                }
            });
    }

    void LocalPlayerPanelSession::ApplyCurrentSettings()
    {
        Publish(_currentState);
    }

    ScoreSaber::Data::LocalPlayerPanelState LocalPlayerPanelSession::CurrentState() const
    {
        return _currentState;
    }

    void LocalPlayerPanelSession::SetStateChangedCallback(StateChangedCallback callback)
    {
        _stateChanged = std::move(callback);
    }

    void LocalPlayerPanelSession::Publish(ScoreSaber::Data::LocalPlayerPanelState state)
    {
        _currentState = state;
        if (_stateChanged)
        {
            _stateChanged(_currentState);
        }
    }
}
