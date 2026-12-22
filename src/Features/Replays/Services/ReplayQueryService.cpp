#include "Features/Replays/Services/ReplayQueryService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Features/Replays/ReplayLimits.hpp"
#include "logging.hpp"

DEFINE_TYPE(ScoreSaber::ReplaySystem::Services, ReplayQueryService);

namespace ScoreSaber::ReplaySystem::Services
{
    void ReplayQueryService::ctor(
        ReplayStorageService* replayStorageService,
        RecentReplayCache* recentReplayCache,
        Features::LocalPlays::Services::LocalPlayStore* localPlayStore)
    {
        INVOKE_CTOR();
        _replayStorageService = replayStorageService;
        _recentReplayCache = recentReplayCache;
        _localPlayStore = localPlayStore;
    }

    std::optional<std::vector<char>> ReplayQueryService::GetReplayData(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        const ScoreSaber::Data::Score& score,
        const std::string& legacyReplayFileName,
        const std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord>& localRecord,
        const Data::LeaderboardDetails* leaderboard)
    {
        if (localRecord && _localPlayStore)
        {
            auto localPlayReplay = _localPlayStore->ReadReplay(localRecord.get());
            if (localPlayReplay.has_value() && !localPlayReplay->empty())
            {
                return localPlayReplay;
            }
        }

        if (score.id > 0)
        {
            try
            {
                Core::Api::ScoreSaberApiClient apiClient;
                std::vector<char> replayData = apiClient.DownloadReplay(score.id);
                if (!replayData.empty())
                {
                    if (replayData.size() <= ReplayLimits::MaxCompressedReplayBytes)
                    {
                        return replayData;
                    }

                    ERROR("Downloaded replay is too large: {} bytes", replayData.size());
                }
            }
            catch (const std::exception& exception)
            {
                INFO("Failed to download ScoreSaber replay, checking local fallback: {:s}", exception.what());
            }
        }

        if (leaderboard && _recentReplayCache)
        {
            auto recent = _recentReplayCache->Read(*leaderboard, score);
            if (recent.has_value() && !recent->empty())
            {
                return recent;
            }
        }

        return _replayStorageService->ReadLocalReplay(beatmapLevel, beatmapKey, score, legacyReplayFileName);
    }
}
