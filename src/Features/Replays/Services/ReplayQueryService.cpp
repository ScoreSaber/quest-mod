#include "Features/Replays/Services/ReplayQueryService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Features/Replays/ReplayLimits.hpp"
#include "logging.hpp"

DEFINE_TYPE(ScoreSaber::ReplaySystem::Services, ReplayQueryService);

namespace ScoreSaber::ReplaySystem::Services
{
    void ReplayQueryService::ctor(ReplayStorageService* replayStorageService)
    {
        INVOKE_CTOR();
        _replayStorageService = replayStorageService;
    }

    std::optional<std::vector<char>> ReplayQueryService::GetReplayData(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName)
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

        return _replayStorageService->ReadLocalReplay(beatmapLevel, beatmapKey, score, legacyReplayFileName);
    }
}
