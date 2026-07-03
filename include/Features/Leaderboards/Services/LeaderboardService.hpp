#pragma once
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"
#include "Features/Leaderboards/Domain/LeaderboardSnapshot.hpp"
#include "Features/Replays/ReplayStorageService.hpp"

namespace ScoreSaber::Services::LeaderboardService
{
    ScoreSaber::Data::InternalLeaderboard GetLeaderboardError(std::string error, bool leaderboardNotFound = false);
    ScoreSaber::Data::InternalLeaderboard ParseLeaderboardData(ScoreSaber::Data::LeaderboardSnapshot currentLeaderboard, GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, PlatformLeaderboardsModel::ScoresScope scope,
                                                   int page, bool filterAroundCountry, int maxScore, ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService = nullptr);
} // namespace ScoreSaber::Services::LeaderboardService
