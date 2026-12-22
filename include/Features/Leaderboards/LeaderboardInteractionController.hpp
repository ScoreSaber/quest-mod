#pragma once

#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"

#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards, LeaderboardInteractionController, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession*, _leaderboardSession);
    DECLARE_CTOR(ctor, ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession);

  public:
    void SelectScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry);
    void TogglePlayerPlays();
    void TogglePlayerPlaysSort(Data::PlayerPlaysSortField field);
    void SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter);
    void PageUp();
    void PageDown();
};
