#include "Features/Leaderboards/LeaderboardPresentationController.hpp"

#include "Features/Players/Services/PlayerService.hpp"
#include "Utils/AsyncUtils.hpp"

#include <utility>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards, LeaderboardPresentationController);

namespace ScoreSaber::Features::Leaderboards
{
    void LeaderboardPresentationController::ctor(ScoreSaber::Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession,
                                                 ScoreSaber::Features::Leaderboards::Services::LeaderboardTweeningService* leaderboardTweeningService)
    {
        INVOKE_CTOR();
        _localPlayerPanelSession = localPlayerPanelSession;
        _leaderboardTweeningService = leaderboardTweeningService;
        _localPlayerPanelSession->SetStateChangedCallback([this](ScoreSaber::Data::LocalPlayerPanelState state) {
            ApplyLocalPlayerPanelState(std::move(state));
        });
    }

    void LeaderboardPresentationController::Reset()
    {
        _platformLeaderboardViewController = nullptr;
        _tableView = nullptr;
        _loadingControl = nullptr;
        _pageUpButton = nullptr;
        _pageDownButton = nullptr;
        _banner = nullptr;
        _scoreInfoButtonHandler = nullptr;

        if (_avatarCancellation != nullptr)
        {
            _avatarCancellation->Cancel();
            _avatarCancellation->Dispose();
            _avatarCancellation = nullptr;
        }

        _avatarHost.Reset();
    }

    void LeaderboardPresentationController::BindControls(GlobalNamespace::PlatformLeaderboardViewController* platformLeaderboardViewController,
                                                         ScoreSaber::UI::Other::Banner* banner,
                                                         ScoreSaber::CustomTypes::Components::LeaderboardScoreInfoButtonHandler* scoreInfoButtonHandler,
                                                         GlobalNamespace::LeaderboardTableView* tableView,
                                                         GlobalNamespace::LoadingControl* loadingControl,
                                                         UnityEngine::UI::Button* pageUpButton,
                                                         UnityEngine::UI::Button* pageDownButton)
    {
        _platformLeaderboardViewController = platformLeaderboardViewController;
        _banner = banner;
        _scoreInfoButtonHandler = scoreInfoButtonHandler;
        _tableView = tableView;
        _loadingControl = loadingControl;
        _pageUpButton = pageUpButton;
        _pageDownButton = pageDownButton;

        auto currentPanelState = _localPlayerPanelSession->CurrentState();
        auto initialPanelState = ScoreSaber::Data::LocalPlayerPanelState::Initial();
        if (_banner != nullptr &&
            (!currentPanelState.isLoaded ||
             currentPanelState.player.has_value() ||
             !currentPanelState.promptErrorText.empty() ||
             currentPanelState.globalRankingText != initialPanelState.globalRankingText))
        {
            ApplyLocalPlayerPanelState(std::move(currentPanelState));
        }
    }

    void LeaderboardPresentationController::AddAvatar(ScoreSaber::UI::Other::ProfilePictureView avatar)
    {
        _avatarHost.AddAvatar(avatar);
    }

    void LeaderboardPresentationController::ClearAvatars()
    {
        _avatarHost.ClearAvatars();
    }

    void LeaderboardPresentationController::ApplyState(const ScoreSaber::Data::LeaderboardScreenState& state)
    {
        if (_loadingControl == nullptr)
        {
            return;
        }

        ApplyPageControls(state);

        if (_leaderboardTweeningService != nullptr)
        {
            _leaderboardTweeningService->ClearTweensByPrefix("avatar");
        }

        if (state.status == Data::LeaderboardScreenStatus::Loading)
        {
            _loadingControl->ShowLoading("");
            ResetAvatarCancellation();
            ClearAvatars();
            return;
        }

        if (_banner != nullptr)
        {
            _banner->DismissLoadingPrompt();
        }

        if (state.status == Data::LeaderboardScreenStatus::Loaded && state.leaderboard.has_value() && state.leaderboard->leaderboard.has_value() && state.leaderboard->leaderboardMap.has_value())
        {
            auto& internalLeaderboard = state.leaderboard.value();
            auto& leaderboardDetails = internalLeaderboard.leaderboardMap->leaderboardInfo.leaderboard;
            SetRankedStatus(leaderboardDetails);
            if (_tableView != nullptr)
            {
                _tableView->SetScores(internalLeaderboard.leaderboardItems.getPtr(), state.playerScoreIndex);
            }
            if (_avatarCancellation == nullptr)
            {
                ResetAvatarCancellation();
            }
            _avatarHost.LoadAvatars(internalLeaderboard, _avatarCancellation->Token);
            _loadingControl->ShowText("", false);
            _loadingControl->Hide();
            if (_scoreInfoButtonHandler != nullptr)
            {
                _scoreInfoButtonHandler->set_scoreCollection(internalLeaderboard.leaderboardMap.value().scores);
            }
            return;
        }

        if (state.leaderboard.has_value() && state.leaderboard->leaderboardMap.has_value())
        {
            SetRankedStatus(state.leaderboard->leaderboardMap->leaderboardInfo.leaderboard);
        }
        else if (state.status == Data::LeaderboardScreenStatus::NoLeaderboard && _banner != nullptr)
        {
            _banner->set_status(state.rankedStatus, 0);
        }
        SetErrorState(state.errorText, state.showRefreshButton);
        ClearAvatars();
    }

    void LeaderboardPresentationController::SetRankedStatus(const ScoreSaber::Data::LeaderboardDetails& leaderboardInfo)
    {
        if (_banner == nullptr)
        {
            return;
        }

        if (leaderboardInfo.status == Data::LeaderboardStatus::Ranked)
        {
            if (leaderboardInfo.positiveModifiers)
            {
                _banner->set_status("Ranked (DA = +0.02, GN +0.04)", leaderboardInfo.id);
            }
            else
            {
                _banner->set_status("Ranked (modifiers disabled)", leaderboardInfo.id);
            }
            return;
        }

        if (leaderboardInfo.status == Data::LeaderboardStatus::Qualified)
        {
            _banner->set_status("Qualified", leaderboardInfo.id);
            return;
        }

        if (leaderboardInfo.status == Data::LeaderboardStatus::Loved)
        {
            _banner->set_status("Loved", leaderboardInfo.id);
            return;
        }
        _banner->set_status("Unranked", leaderboardInfo.id);
    }

    void LeaderboardPresentationController::SetErrorState(const std::string& errorText, bool showRefreshButton)
    {
        if (_loadingControl == nullptr)
        {
            return;
        }

        _loadingControl->Hide();
        _loadingControl->ShowText(errorText, showRefreshButton);
    }

    void LeaderboardPresentationController::SetUploadState(bool state, bool success, const std::string& errorMessage)
    {
        ScoreSaber::Utils::Async::Main([this, state, success, errorMessage]() {
            if (_platformLeaderboardViewController == nullptr || _banner == nullptr)
            {
                return;
            }

            if (state)
            {
                _platformLeaderboardViewController->_loadingControl->ShowLoading("");
                _banner->set_loading(true);
                _banner->set_prompt("Uploading score...", -1, true);
                ClearAvatars();
                return;
            }

            _platformLeaderboardViewController->Refresh(true, true);

            if (success)
            {
                _banner->set_prompt("<color=#89fc81>Score uploaded successfully</color>", 5);
                ScoreSaber::Services::PlayerService::UpdatePlayerInfo();
            }
            else
            {
                _banner->set_prompt(errorMessage, 5);
            }
        });
    }

    void LeaderboardPresentationController::SetPrompt(const std::string& text, int dismissTime)
    {
        if (_banner == nullptr)
        {
            return;
        }

        _banner->set_prompt(text, dismissTime);
    }

    void LeaderboardPresentationController::ApplyLocalPlayerPanelState(ScoreSaber::Data::LocalPlayerPanelState state)
    {
        ScoreSaber::Utils::Async::Main([this, state = std::move(state)] {
            if (_banner == nullptr)
            {
                return;
            }

            _banner->set_loading(!state.isLoaded);
            if (!state.isLoaded)
            {
                return;
            }

            if (state.player.has_value())
            {
                _banner->set_special_panel(state.usesWilliumsPanel, state.usesDenyahPanel);
                _banner->set_ranking(state.player->rank, state.player->pp);
                return;
            }

            _banner->set_loading(false);
            _banner->set_special_panel(false, false);
            if (!state.promptErrorText.empty())
            {
                _banner->Prompt(state.promptErrorText, false, state.promptDismissTime, nullptr);
            }
            else if (!state.globalRankingText.empty())
            {
                _banner->set_prompt(state.globalRankingText, 5);
            }
        });
    }

    void LeaderboardPresentationController::ApplyPageControls(const ScoreSaber::Data::LeaderboardScreenState& state)
    {
        if (_pageUpButton != nullptr)
        {
            _pageUpButton->interactable = state.canPageUp;
        }
        if (_pageDownButton != nullptr)
        {
            _pageDownButton->interactable = state.canPageDown;
        }
    }

    void LeaderboardPresentationController::ResetAvatarCancellation()
    {
        if (_avatarCancellation != nullptr)
        {
            _avatarCancellation->Cancel();
            _avatarCancellation->Dispose();
        }
        _avatarCancellation = System::Threading::CancellationTokenSource::New_ctor();
    }
}
