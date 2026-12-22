#pragma once
#include <System/Object.hpp>

#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/Replays/RecentReplayCache.hpp"
#include "Features/Replays/ReplayStorageService.hpp"
#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::Services, ReplayQueryService, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayStorageService*, _replayStorageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::RecentReplayCache*, _recentReplayCache);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::LocalPlays::Services::LocalPlayStore*, _localPlayStore);
    DECLARE_CTOR(
        ctor,
        ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
        ScoreSaber::ReplaySystem::RecentReplayCache* recentReplayCache,
        ScoreSaber::Features::LocalPlays::Services::LocalPlayStore* localPlayStore);

  public:
    std::optional<std::vector<char>> GetReplayData(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        const ScoreSaber::Data::Score& score,
        const std::string& legacyReplayFileName = "",
        const std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord>& localRecord = nullptr,
        const Data::LeaderboardDetails* leaderboard = nullptr);
};
