#pragma once

#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenLoader.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/Realms/RealmSelection.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <System/IDisposable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Leaderboards::Services,
    LeaderboardScreenSession,
    Il2CppObject,
    System::IDisposable*)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenLoader*, _leaderboardLoader);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::LocalPlays::Services::LocalPlayStore*, _localPlayStore);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Realms::RealmSelection*, _realms);
    DECLARE_INSTANCE_FIELD_PRIVATE(int, _page);
    DECLARE_INSTANCE_FIELD_PRIVATE(bool, _filterAroundCountry);
    DECLARE_INSTANCE_FIELD_PRIVATE(bool, _viewingPlayerPlays);
    DECLARE_INSTANCE_FIELD_PRIVATE(int, _currentRefreshId);

    DECLARE_CTOR(
        ctor,
        ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenLoader* leaderboardLoader,
        ScoreSaber::Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
        ScoreSaber::Features::Realms::RealmSelection* realms);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  public:
    void Reset();
    void SetBeatmap(GlobalNamespace::BeatmapKey beatmapKey);
    void ClearBeatmap();
    void SelectScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry);
    void TogglePlayerPlays();
    void TogglePlayerPlaysSort(Data::PlayerPlaysSortField field);
    void SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter);
    void RefreshFromFirstPage();
    void PageUp();
    void PageDown();
    int Page();
    bool FilterAroundCountry();
    bool ViewingPlayerPlays() const;
    bool IsViewingPlayerPlays() const;
    Data::PlayerPlaysViewOptions PlayerPlaysOptions() const { return _playerPlaysOptions; }
    int BeginRefresh(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry);
    bool IsCurrentRefresh(int refreshId);
    bool CanPageScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry) const;

  private:
    GlobalNamespace::PlatformLeaderboardsModel::ScoresScope _scope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope::Global;
    Data::PlayerPlaysViewOptions _playerPlaysOptions = Data::PlayerPlaysViewOptions::Default();
    std::string _lastLevelId;
    int _lastDifficulty = -1;
    int _lastDifficultyRating = 0;
    std::string _lastCharacteristic;
    uint64_t _playSavedToken = 0;
    uint64_t _realmChangedToken = 0;

    void HandleLocalPlaySaved(const std::shared_ptr<LocalPlays::Domain::LocalPlayRecord>& record);
    void HandleRealmChanged();
};
