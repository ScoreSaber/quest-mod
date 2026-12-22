#pragma once

#include "Features/Leaderboards/Domain/LeaderboardInfoMap.hpp"
#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Domain/ScoreMap.hpp"
#include "Features/Leaderboards/Services/BeatmapScoreTimelineService.hpp"
#include "Features/Leaderboards/Services/LeaderboardQueryService.hpp"
#include "Features/Leaderboards/Services/MaxScoreCache.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Features/Replays/RecentReplayCache.hpp"
#include "Features/Replays/ReplayStorageService.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>

#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace ScoreSaber::Features::Leaderboards::Services
{
    struct LoadResult
    {
        ScoreSaber::Data::LeaderboardScreenState state;
        int maxScore = 0;
    };

    struct PlayerPlaysSnapshot
    {
        std::string levelId;
        int difficulty = 0;
        std::string characteristic;
        std::string playerId;
        Data::LeaderboardInfoMap infoMap;
        std::vector<Data::ScoreMap> allPlays;

        bool Matches(GlobalNamespace::BeatmapKey beatmapKey, const std::string& id) const;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::Services, LeaderboardScreenLoader, Il2CppObject)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Utils::MaxScoreCache*, _maxScoreCache);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::BeatmapScoreTimelineService*, _timelineService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService*, _leaderboardQueryService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::LocalPlayerPanelSession*, _localPlayerPanelSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::LocalPlays::Services::LocalPlayStore*, _localPlayStore);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayStorageService*, _replayStorageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::RecentReplayCache*, _recentReplayCache);

    DECLARE_CTOR(
        ctor,
        ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
        ScoreSaber::Features::Leaderboards::Services::BeatmapScoreTimelineService* timelineService,
        ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
        ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
        ScoreSaber::Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession,
        ScoreSaber::Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
        ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
        ScoreSaber::ReplaySystem::RecentReplayCache* recentReplayCache);

  public:
    bool CanPageScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry) const;
    void InvalidatePlayerPlaysCache();
    std::optional<Data::LeaderboardScreenState> TryBuildCachedPlayerPlaysState(
        GlobalNamespace::BeatmapKey beatmapKey,
        int page,
        Data::PlayerPlaysViewOptions options);

    void Load(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope,
        int page,
        bool filterAroundCountry,
        bool viewingPlayerPlays,
        Data::PlayerPlaysViewOptions playerPlaysOptions,
        std::function<void(LoadResult)> finished);

  private:
    std::mutex _cacheLock;
    std::shared_ptr<PlayerPlaysSnapshot> _cachedPlayerPlays;
    uint64_t _cacheGeneration = 0;

    void LoadPlayerPlays(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        int page,
        Data::PlayerPlaysViewOptions options,
        std::function<void(LoadResult)> finished);

    void AttachLocalRecords(Data::LeaderboardMap& leaderboard, const std::string& playerId);
    void TryAttachLocalRecord(
        Data::ScoreMap& scoreMap,
        const std::string& playerId,
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode);
    std::string GetPlayerId() const;
};
