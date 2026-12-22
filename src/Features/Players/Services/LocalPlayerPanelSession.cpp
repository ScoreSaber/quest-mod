#include "Features/Players/Services/LocalPlayerPanelSession.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <utility>

DEFINE_TYPE(ScoreSaber::Features::Players::Services, LocalPlayerPanelSession);

namespace ScoreSaber::Features::Players::Services
{
    void LocalPlayerPanelSession::ctor(GameSessionService* gameSessionService, Realms::RealmSelection* realms)
    {
        INVOKE_CTOR();
        _gameSessionService = gameSessionService;
        _realms = realms;
        _currentState = ScoreSaber::Data::LocalPlayerPanelState::Initial();
        if (_realms)
        {
            SafePtr<LocalPlayerPanelSession> self(this);
            _realmChangedToken = _realms->Changed.Add([self]() {
                if (self)
                {
                    self->Refresh(nullptr, true);
                }
            });
        }
    }

    void LocalPlayerPanelSession::Dispose()
    {
        {
            std::lock_guard lock(_mutex);
            ++_refreshGen;
            _stateChanged = nullptr;
        }
        if (_realms && _realmChangedToken != 0)
        {
            _realms->Changed.Remove(_realmChangedToken);
            _realmChangedToken = 0;
        }
    }

    ScoreSaber::Data::LocalPlayerPanelState LocalPlayerPanelSession::Load()
    {
        std::optional<ScoreSaber::Data::GameSession> session = _gameSessionService->GetGameSession();
        if (!session.has_value())
        {
            return ScoreSaber::Data::LocalPlayerPanelState::Unavailable();
        }

        try
        {
            Core::Api::ScoreSaberApiClient apiClient;
            Data::Player player = apiClient.GetPlayerProfile(session->playerId, true);
            return ScoreSaber::Data::LocalPlayerPanelState::WithPlayer(std::move(player));
        }
        catch (const Core::Api::Generated::ApiException& ex)
        {
            if (ex.statusCode == 404)
            {
                return ScoreSaber::Data::LocalPlayerPanelState::Message("Welcome to ScoreSaber! Set a score to create a profile");
            }
            ERROR("Failed to load local player profile: {:s}", ex.what());
            throw;
        }
    }

    void LocalPlayerPanelSession::Refresh(std::function<void(ScoreSaber::Data::LocalPlayerPanelState)> finished, bool clearPlayer)
    {
        uint64_t gen = 0;
        ScoreSaber::Data::LocalPlayerPanelState loadingState;
        {
            std::lock_guard lock(_mutex);
            gen = ++_refreshGen;
            if (clearPlayer || !_currentState.player.has_value())
            {
                loadingState = ScoreSaber::Data::LocalPlayerPanelState::Loading(ScoreSaber::Data::LocalPlayerPanelState::Initial());
            }
            else
            {
                loadingState = ScoreSaber::Data::LocalPlayerPanelState::Loading(_currentState);
            }
        }
        Publish(std::move(loadingState));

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
            [self, gen, finished = std::move(finished)](ScoreSaber::Data::LocalPlayerPanelState state) {
                if (!self)
                {
                    return;
                }
                {
                    std::lock_guard lock(self->_mutex);
                    if (self->_refreshGen != gen)
                    {
                        return;
                    }
                }
                self->Publish(state);
                if (finished)
                {
                    finished(state);
                }
            });
    }

    void LocalPlayerPanelSession::ApplyCurrentSettings()
    {
        Publish(CurrentState());
    }

    void LocalPlayerPanelSession::Clear()
    {
        {
            std::lock_guard lock(_mutex);
            ++_refreshGen;
        }
        Publish(ScoreSaber::Data::LocalPlayerPanelState::Unavailable());
    }

    ScoreSaber::Data::LocalPlayerPanelState LocalPlayerPanelSession::CurrentState() const
    {
        std::lock_guard lock(_mutex);
        return _currentState;
    }

    void LocalPlayerPanelSession::SetStateChangedCallback(StateChangedCallback callback)
    {
        std::lock_guard lock(_mutex);
        _stateChanged = std::move(callback);
    }

    void LocalPlayerPanelSession::Publish(ScoreSaber::Data::LocalPlayerPanelState state)
    {
        StateChangedCallback callback;
        {
            std::lock_guard lock(_mutex);
            _currentState = std::move(state);
            state = _currentState;
            callback = _stateChanged;
        }
        if (callback)
        {
            callback(state);
        }
    }
}
