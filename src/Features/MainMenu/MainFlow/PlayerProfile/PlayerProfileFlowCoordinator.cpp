#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerProfileFlowCoordinator.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile, PlayerProfileFlowCoordinator);

namespace ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile
{
    void PlayerProfileFlowCoordinator::ctor()
    {
        INVOKE_CTOR();
        HMUI::FlowCoordinator::_ctor();
    }

    void PlayerProfileFlowCoordinator::Construct(
        PlayerScoresViewController* scoresViewController,
        Players::Services::GameSessionService* gameSessionService,
        Realms::RealmSelection* realms)
    {
        _scoresViewController = scoresViewController;
        _gameSessionService = gameSessionService;
        _realms = realms;

        if (_scoresViewController)
        {
            _mapSelectedToken = _scoresViewController->MapSelected.Add([this](GlobalNamespace::BeatmapLevel* level, GlobalNamespace::BeatmapKey key) {
                MapSelected.Invoke(level, key);
            });
            _rankingsSelectedToken = _scoresViewController->RankingsSelected.Add([this]() {
                RankingsSelected.Invoke();
            });
            _playerScoresSelectedToken = _scoresViewController->PlayerScoresSelected.Add([this](const std::string& playerId) {
                Prepare(playerId, Data::PlayerPlaysTab::Top);
            });
        }
        if (_realms)
        {
            SafePtrUnity<PlayerProfileFlowCoordinator> self(this);
            _realmChangedToken = _realms->Changed.Add([self]() {
                if (self) self->HandleRealmChanged();
            });
        }
    }

    void PlayerProfileFlowCoordinator::HandleRealmChanged()
    {
        ++_loadGen;
        if (_scoresViewController) _scoresViewController->RealmChanged();
        if (get_isActivated())
        {
            LoadProfile();
        }
        else
        {
            _pendingProfileLoad = true;
        }
    }

    void PlayerProfileFlowCoordinator::Prepare(const std::string& playerId, Data::PlayerPlaysTab initialTab)
    {
        _playerId = playerId;
        if (_scoresViewController) _scoresViewController->Prepare(playerId, initialTab);
        if (get_isActivated())
        {
            _pendingProfileLoad = false;
            LoadProfile();
        }
        else
        {
            _pendingProfileLoad = true;
        }
    }

    void PlayerProfileFlowCoordinator::SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator)
    {
        _lastFlowCoordinator = flowCoordinator;
    }

    void PlayerProfileFlowCoordinator::DidActivate(bool firstActivation, bool addedToHierarchy, bool)
    {
        if (firstActivation)
        {
            SetTitle("ScoreSaber", HMUI::ViewController::AnimationType::In);
            set_showBackButton(true);
            ProvideInitialViewControllers(_scoresViewController, nullptr, nullptr, nullptr, nullptr);
        }

        if (addedToHierarchy || _pendingProfileLoad)
        {
            _pendingProfileLoad = false;
            LoadProfile();
        }
    }

    void PlayerProfileFlowCoordinator::DidDeactivate(bool, bool)
    {
        ++_loadGen;
    }

    void PlayerProfileFlowCoordinator::BackButtonWasPressed(HMUI::ViewController*)
    {
        SetLeftScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        SetRightScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        if (_lastFlowCoordinator)
        {
            _lastFlowCoordinator->DismissFlowCoordinator(this, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
        }
    }

    void PlayerProfileFlowCoordinator::LoadProfile()
    {
        uint64_t gen = ++_loadGen;
        std::string targetId = !_playerId.empty() ? _playerId : (_gameSessionService ? _gameSessionService->GetLocalPlayerId() : "");
        if (targetId.empty())
        {
            return;
        }

        SafePtrUnity<PlayerProfileFlowCoordinator> self(this);
        Utils::Async::RunThenMain(
            [targetId]() -> std::optional<Data::Player> {
                try
                {
                    Core::Api::ScoreSaberApiClient apiClient;
                    return apiClient.GetPlayerProfile(targetId, true);
                }
                catch (const std::exception& ex)
                {
                    ERROR("Failed to load ScoreSaber player profile {}: {:s}", targetId, ex.what());
                    return std::nullopt;
                }
            },
            [self, gen](std::optional<Data::Player> result) {
                if (!self || self->_loadGen != gen || !result.has_value()) return;
                if (self->_scoresViewController) self->_scoresViewController->ApplyProfile(*result);
            });
    }

    void PlayerProfileFlowCoordinator::OnDestroy()
    {
        ++_loadGen;
        if (_realms && _realmChangedToken != 0)
        {
            _realms->Changed.Remove(_realmChangedToken);
            _realmChangedToken = 0;
        }
        if (_scoresViewController)
        {
            if (_mapSelectedToken != 0)
            {
                _scoresViewController->MapSelected.Remove(_mapSelectedToken);
                _mapSelectedToken = 0;
            }
            if (_rankingsSelectedToken != 0)
            {
                _scoresViewController->RankingsSelected.Remove(_rankingsSelectedToken);
                _rankingsSelectedToken = 0;
            }
            if (_playerScoresSelectedToken != 0)
            {
                _scoresViewController->PlayerScoresSelected.Remove(_playerScoresSelectedToken);
                _playerScoresSelectedToken = 0;
            }
        }
    }
}
