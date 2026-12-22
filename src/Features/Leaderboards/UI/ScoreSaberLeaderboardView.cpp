#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"

#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Leaderboards/LeaderboardBeatmapController.hpp"
#include "Features/Leaderboards/LeaderboardInteractionController.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenLoader.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardPanel.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Features/ScoreSubmission/ScoreSubmissionController.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "logging.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <bsml/shared/Helpers/getters.hpp>

using namespace GlobalNamespace;

namespace ScoreSaber::UI::Other::ScoreSaberLeaderboardView
{
    namespace
    {
        using ScoreSaberLeaderboardPanel = Features::Leaderboards::UI::ScoreSaberLeaderboardPanel;
        using LeaderboardBeatmapController = Features::Leaderboards::LeaderboardBeatmapController;
        using LeaderboardInteractionController = Features::Leaderboards::LeaderboardInteractionController;
        using LeaderboardScreenLoader = Features::Leaderboards::Services::LeaderboardScreenLoader;
        using LeaderboardScreenSession = Features::Leaderboards::Services::LeaderboardScreenSession;
        using GameSessionService = Features::Players::Services::GameSessionService;
        using LocalPlayerPanelSession = Features::Players::Services::LocalPlayerPanelSession;

        SafePtrUnity<PlatformLeaderboardViewController> _platformVC;
        SafePtrUnity<ScoreSaberLeaderboardPanel> _panel;
        bool _activated = false;
        bool _allowReplayWatching = true;
        int _authRequestId = 0;
        uint64_t _loginStatusToken = 0;
        PlatformLeaderboardsModel::ScoresScope _currentScope = PlatformLeaderboardsModel::ScoresScope::Global;
        bool _currentFilterCountry = false;
        std::string _lastBeatmapId;
        int _lastBeatmapDifficulty = -1;
        std::string _lastBeatmapCharacteristic;

        bool BeatmapChanged(BeatmapKey key)
        {
            std::string levelId = key.levelId ? static_cast<std::string>(key.levelId) : "";
            int diff = static_cast<int>(key.difficulty);
            std::string ch = (key.beatmapCharacteristic && key.beatmapCharacteristic->serializedName)
                ? static_cast<std::string>(key.beatmapCharacteristic->serializedName)
                : "";
            if (levelId == _lastBeatmapId && diff == _lastBeatmapDifficulty && ch == _lastBeatmapCharacteristic)
            {
                return false;
            }
            _lastBeatmapId = std::move(levelId);
            _lastBeatmapDifficulty = diff;
            _lastBeatmapCharacteristic = std::move(ch);
            return true;
        }

        template <typename T>
        T* ResolveOptional()
        {
            auto* container = BSML::Helpers::GetDiContainer();
            return container ? container->TryResolve<T*>() : nullptr;
        }

        void SyncPlayerPanel(const Data::LocalPlayerPanelState& state)
        {
            if (!_panel) return;
            auto* gameSession = ResolveOptional<GameSessionService>();
            bool showSignIn = false;
            bool showRetry = false;
            std::string retryMessage;
            if (!state.player.has_value() && gameSession)
            {
                auto status = gameSession->GetStatus();
                if (status == GameSessionService::LoginStatus::Unpaired)
                {
                    showSignIn = true;
                }
                else if (status == GameSessionService::LoginStatus::Error)
                {
                    if (!gameSession->HasSavedCredential())
                    {
                        showSignIn = true;
                    }
                    else
                    {
                        showRetry = true;
                        retryMessage = gameSession->GetStatusMessage();
                    }
                }
            }
            _panel->ApplyPlayerPanelState(state, showSignIn, showRetry, retryMessage);
        }

        void EnsurePlayerSessionWired()
        {
            auto* panelSession = ResolveOptional<LocalPlayerPanelSession>();
            if (!panelSession) return;
            panelSession->SetStateChangedCallback([](Data::LocalPlayerPanelState state) {
                Utils::Async::Main([state]() {
                    SyncPlayerPanel(state);
                });
            });
            auto currentState = panelSession->CurrentState();
            SyncPlayerPanel(currentState);

            auto* gameSession = ResolveOptional<GameSessionService>();
            if (gameSession && _loginStatusToken == 0)
            {
                _loginStatusToken = gameSession->AddLoginStatusChangedHandler([](GameSessionService::LoginStatus status, const std::string&) {
                    if (auto* ps = ResolveOptional<LocalPlayerPanelSession>())
                    {
                        if (status == GameSessionService::LoginStatus::Success)
                        {
                            ps->Refresh([](Data::LocalPlayerPanelState state) {
                                Utils::Async::Main([state]() {
                                    SyncPlayerPanel(state);
                                });
                            });
                        }
                        else
                        {
                            SyncPlayerPanel(ps->CurrentState());
                        }
                    }
                    if (_activated && (status == GameSessionService::LoginStatus::Success || status == GameSessionService::LoginStatus::Unpaired))
                    {
                        RefreshLeaderboard();
                    }
                });
            }
            if (gameSession && gameSession->GetStatus() == GameSessionService::LoginStatus::None)
            {
                int reqId = ++_authRequestId;
                gameSession->EnsureAuthenticated(false, [reqId](GameSessionService::LoginStatus) {
                    (void)reqId;
                });
            }
        }

        void ApplyCachedPlayerPlaysOrRefresh()
        {
            if (!_activated || !_platformVC || !_panel)
            {
                return;
            }
            auto* session = ResolveOptional<LeaderboardScreenSession>();
            auto* loader = ResolveOptional<LeaderboardScreenLoader>();
            if (session && loader && session->IsViewingPlayerPlays())
            {
                if (auto cached = loader->TryBuildCachedPlayerPlaysState(_platformVC->_beatmapKey, session->Page(), session->PlayerPlaysOptions()); cached.has_value())
                {
                    session->BeginRefresh(_currentScope, _currentFilterCountry);
                    _panel->ApplyState(*cached);
                    return;
                }
            }
            _platformVC->Refresh(true, true);
        }
    }

    void OnSoftRestart()
    {
        _activated = false;
        ++_authRequestId;
        if (_loginStatusToken != 0)
        {
            if (auto* gameSession = ResolveOptional<GameSessionService>())
            {
                gameSession->RemoveLoginStatusChangedHandler(_loginStatusToken);
            }
            _loginStatusToken = 0;
        }
        if (auto* session = ResolveOptional<LeaderboardScreenSession>())
        {
            session->Reset();
        }
        _allowReplayWatching = true;
        _panel = nullptr;
        _platformVC = nullptr;
        _currentScope = PlatformLeaderboardsModel::ScoresScope::Global;
        _currentFilterCountry = false;
        _lastBeatmapId.clear();
        _lastBeatmapDifficulty = -1;
        _lastBeatmapCharacteristic.clear();
    }

    void EnsureActiveForSupportedMap(PlatformLeaderboardViewController* self)
    {
        if (!self) return;
        if (!_panel || !_platformVC || _platformVC.ptr() != self)
        {
            _platformVC = self;
            _panel = ScoreSaberLeaderboardPanel::Attach(self);
        }

        _activated = true;
        if (_panel)
        {
            _panel->AllowReplayWatching(_allowReplayWatching);
            if (!_panel->IsShowingForSupportedMap())
            {
                _panel->ShowForSupportedMap();
            }
        }
        EnsurePlayerSessionWired();
    }

    void EarlyDidActivate(PlatformLeaderboardViewController* self, bool, bool, bool)
    {
        if (!self) return;
        if (!_panel || !_platformVC || _platformVC.ptr() != self)
        {
            _platformVC = self;
            _panel = ScoreSaberLeaderboardPanel::Attach(self);
        }
        BeatmapChanged(self->_beatmapKey);
        if (auto* beatmapController = ResolveOptional<LeaderboardBeatmapController>())
        {
            beatmapController->OnLeaderboardSet(self->_beatmapKey);
        }
    }

    void DidActivate(PlatformLeaderboardViewController* self, bool, bool, bool)
    {
        if (!self) return;
        if (!_panel || !_platformVC || _platformVC.ptr() != self)
        {
            _platformVC = self;
            _panel = ScoreSaberLeaderboardPanel::Attach(self);
        }
        if (_panel && _panel->IsShowingForSupportedMap())
        {
            _panel->SyncPlatformControls();
        }
    }

    void DidDeactivate()
    {
        if (_panel)
        {
            _panel->HideModals();
        }
    }

    void HideForUnsupportedMap(PlatformLeaderboardViewController* self)
    {
        if (_panel && (!_platformVC || _platformVC.ptr() == self))
        {
            _panel->HideForUnsupportedMap();
        }
    }

    bool IsShowingForSupportedMap()
    {
        return _panel && _panel->IsShowingForSupportedMap();
    }

    void ChangeScope(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry)
    {
        if (!_activated) return;
        _currentScope = scope;
        _currentFilterCountry = filterAroundCountry;
        if (auto* interactionController = ResolveOptional<LeaderboardInteractionController>())
        {
            interactionController->SelectScope(scope, filterAroundCountry);
        }
        if (_platformVC)
        {
            _platformVC->Refresh(true, true);
        }
    }

    void TogglePlayerPlays()
    {
        if (!_activated) return;
        if (auto* interactionController = ResolveOptional<LeaderboardInteractionController>())
        {
            interactionController->TogglePlayerPlays();
        }
        if (_platformVC)
        {
            _platformVC->Refresh(true, true);
        }
    }

    void TogglePlayerPlaysSort(Data::PlayerPlaysSortField field)
    {
        if (!_activated) return;
        if (auto* interactionController = ResolveOptional<LeaderboardInteractionController>())
        {
            interactionController->TogglePlayerPlaysSort(field);
        }
        ApplyCachedPlayerPlaysOrRefresh();
    }

    void SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter)
    {
        if (!_activated) return;
        if (auto* interactionController = ResolveOptional<LeaderboardInteractionController>())
        {
            interactionController->SetPlayerPlaysFilter(filter);
        }
        ApplyCachedPlayerPlaysOrRefresh();
    }

    void RefreshLeaderboard()
    {
        if (!IsShowingForSupportedMap() || !_platformVC) return;
        _platformVC->Refresh(true, true);
    }

    void RefreshLeaderboard(BeatmapLevel* beatmapLevel, BeatmapKey beatmapKey, LeaderboardTableView*,
                            PlatformLeaderboardsModel::ScoresScope, LoadingControl*, int)
    {
        auto* scoreSubmissionController = ResolveOptional<Features::ScoreSubmission::ScoreSubmissionController>();
        if (scoreSubmissionController && scoreSubmissionController->IsUploading())
        {
            return;
        }
        if (!_activated || !_panel)
        {
            return;
        }

        if (BeatmapChanged(beatmapKey))
        {
            if (auto* beatmapController = ResolveOptional<LeaderboardBeatmapController>())
            {
                beatmapController->OnLeaderboardSet(beatmapKey);
            }
        }

        auto* session = ResolveOptional<LeaderboardScreenSession>();
        auto* loader = ResolveOptional<LeaderboardScreenLoader>();
        if (!session || !loader)
        {
            return;
        }

        PlatformLeaderboardsModel::ScoresScope scope = _currentScope;
        bool filterAroundCountry = _currentFilterCountry;
        int page = session->Page();
        bool viewingPlayerPlays = session->IsViewingPlayerPlays();
        auto playerPlaysOptions = session->PlayerPlaysOptions();

        if (viewingPlayerPlays)
        {
            if (auto cached = loader->TryBuildCachedPlayerPlaysState(beatmapKey, page, playerPlaysOptions); cached.has_value())
            {
                session->BeginRefresh(scope, filterAroundCountry);
                _panel->ApplyState(*cached);
                return;
            }
        }

        _panel->ApplyState(Data::LeaderboardScreenState::Loading(
            page,
            session->CanPageScope(scope, filterAroundCountry),
            scope,
            filterAroundCountry,
            viewingPlayerPlays,
            playerPlaysOptions));

        int sessionRefreshId = session->BeginRefresh(scope, filterAroundCountry);

        SafePtr<LeaderboardScreenSession> sessionSafe(session);
        SafePtr<LeaderboardScreenLoader> loaderSafe(loader);
        SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);
        SafePtrUnity<ScoreSaberLeaderboardPanel> panelSafe(_panel.ptr());

        Utils::Async::After(0.25f, [sessionSafe, loaderSafe, beatmapLevelSafe, beatmapKey, scope, viewingPlayerPlays, playerPlaysOptions, panelSafe, sessionRefreshId]() {
            if (!sessionSafe || !sessionSafe->IsCurrentRefresh(sessionRefreshId))
            {
                return;
            }
            Utils::Async::Run([sessionSafe, loaderSafe, beatmapLevelSafe, beatmapKey, scope, viewingPlayerPlays, playerPlaysOptions, panelSafe, sessionRefreshId]() {
                loaderSafe->Load(
                    beatmapLevelSafe.ptr(),
                    beatmapKey,
                    scope,
                    sessionSafe->Page(),
                    sessionSafe->FilterAroundCountry(),
                    viewingPlayerPlays,
                    playerPlaysOptions,
                    gc_aware_function([sessionSafe, panelSafe, sessionRefreshId](Features::Leaderboards::Services::LoadResult result) {
                        Utils::Async::Main([sessionSafe, panelSafe, sessionRefreshId, result]() {
                            if (!sessionSafe || !sessionSafe->IsCurrentRefresh(sessionRefreshId) || !panelSafe)
                            {
                                return;
                            }
                            panelSafe->ApplyState(result.state);
                        });
                    }));
            });
        });
    }

    void DirectionalButtonClicked(PageDirection direction)
    {
        auto* interactionController = ResolveOptional<LeaderboardInteractionController>();
        if (!interactionController) return;
        if (direction == PageDirection::Up)
            interactionController->PageUp();
        else
            interactionController->PageDown();

        ApplyCachedPlayerPlaysOrRefresh();
    }

    void SetUploadState(bool state, bool success, std::string errorMessage)
    {
        if (_panel)
        {
            _panel->SetUploadState(state, success, errorMessage);
        }
    }

    void AllowReplayWatching(bool value)
    {
        _allowReplayWatching = value;
        if (_panel) _panel->AllowReplayWatching(value);
    }

    void OpenPairingModal()
    {
        if (_panel) _panel->OpenPairingModal();
    }
}
