#pragma once

#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/LeaderboardTableView.hpp>
#include <GlobalNamespace/LoadingControl.hpp>
#include <GlobalNamespace/PlatformLeaderboardViewController.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>

#include <string>

namespace ScoreSaber::UI::Other::ScoreSaberLeaderboardView
{
    enum PageDirection
    {
        Up,
        Down,
    };

    void OnSoftRestart();

    void EarlyDidActivate(GlobalNamespace::PlatformLeaderboardViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    void DidActivate(GlobalNamespace::PlatformLeaderboardViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    void EnsureActiveForSupportedMap(GlobalNamespace::PlatformLeaderboardViewController* self);
    void DidDeactivate();
    void HideForUnsupportedMap(GlobalNamespace::PlatformLeaderboardViewController* self);
    bool IsShowingForSupportedMap();
    void ChangeScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry);
    void TogglePlayerPlays();
    void TogglePlayerPlaysSort(Data::PlayerPlaysSortField field);
    void SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter);
    void RefreshLeaderboard();
    void RefreshLeaderboard(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey,
                            GlobalNamespace::LeaderboardTableView* tableView, GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope,
                            GlobalNamespace::LoadingControl* loadingControl, int refreshId);
    void DirectionalButtonClicked(PageDirection direction);
    void SetUploadState(bool state, bool success, std::string errorMessage = "<color=#fc8181>Upload failed</color>");
    void AllowReplayWatching(bool value);
    void OpenPairingModal();
}
