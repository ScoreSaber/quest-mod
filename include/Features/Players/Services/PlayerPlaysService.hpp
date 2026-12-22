#pragma once
#include <System/Object.hpp>

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Api/Paging/PagedResult.hpp"
#include "Core/BeatSaver/BeatSaverService.hpp"
#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Services/BeatmapScoreTimelineService.hpp"
#include "Features/Live/Cancellation.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Replays/RecentReplayCache.hpp"
#include "Features/Replays/ReplayLoader.hpp"
#include "Features/Replays/ReplayStorageService.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace ScoreSaber::Features::Players::Services
{
    enum class PlayReplaySource
    {
        None,
        Server,
        Local
    };

    struct ResolvedBeatmap
    {
        GlobalNamespace::BeatmapLevel* level = nullptr;
        GlobalNamespace::BeatmapKey key{};
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Players::Services, PlayerPlaysService, System::Object)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::BeatSaver::BeatSaverService*, _beatSaver);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::BeatmapScoreTimelineService*, _timelineService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::LocalPlays::Services::LocalPlayStore*, _localPlayStore);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::RecentReplayCache*, _recentReplayCache);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayStorageService*, _replayStorageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayLoader*, _replayLoader);

    DECLARE_CTOR(
        ctor,
        ScoreSaber::Core::BeatSaver::BeatSaverService* beatSaver,
        ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
        ScoreSaber::Features::Leaderboards::Services::BeatmapScoreTimelineService* timelineService,
        ScoreSaber::Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
        ScoreSaber::ReplaySystem::RecentReplayCache* recentReplayCache,
        ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
        ScoreSaber::ReplaySystem::ReplayLoader* replayLoader);

  public:
    static constexpr int PageSize = 6;

    Core::Api::Paging::PagedResult<Data::PlayerPlay> GetPage(const std::string& playerId, Data::PlayerPlaysTab tab, int page, const std::string& search = "");
    PlayReplaySource ReplaySource(const Data::PlayerPlay& play, const std::string& targetPlayerId = "") const;
    bool HasStats(const Data::PlayerPlay& play) const;
    std::optional<Core::Api::Generated::ScoreStatsResponse> GetScoreStats(const Data::PlayerPlay& play) const;
    bool CanDownload(const Data::LeaderboardDetails& leaderboard) const;
    std::optional<ResolvedBeatmap> ResolveMap(const Data::LeaderboardDetails& leaderboard) const;
    std::optional<ResolvedBeatmap> DownloadAndResolveMap(
        const Data::LeaderboardDetails& leaderboard,
        std::function<void(const std::string&)> reportStatus,
        const Features::Live::CancellationToken& cancellationToken);
    bool StartReplay(const Data::PlayerPlay& play, const ResolvedBeatmap& map, std::string& outError);

  private:
    void EnrichPlay(Data::PlayerPlay& play, bool isLocal);
    std::string ResolvePlayerId(const Data::PlayerPlay& play, const std::string& targetPlayerId) const;
    bool IsLocalPlayer(const std::string& playerId) const;
};
