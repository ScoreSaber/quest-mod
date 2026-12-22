#include "Features/Players/Services/PlayerPlaysService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <algorithm>
#include <cctype>
#include <future>
#include <stdexcept>

DEFINE_TYPE(ScoreSaber::Features::Players::Services, PlayerPlaysService);

namespace ScoreSaber::Features::Players::Services
{
    namespace
    {
        std::string Trim(std::string value)
        {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
            return value;
        }
    }

    void PlayerPlaysService::ctor(
        Core::BeatSaver::BeatSaverService* beatSaver,
        GameSessionService* gameSessionService,
        Leaderboards::Services::BeatmapScoreTimelineService* timelineService,
        LocalPlays::Services::LocalPlayStore* localPlayStore,
        ReplaySystem::RecentReplayCache* recentReplayCache,
        ReplaySystem::ReplayStorageService* replayStorageService,
        ReplaySystem::ReplayLoader* replayLoader)
    {
        INVOKE_CTOR();
        _beatSaver = beatSaver;
        _gameSessionService = gameSessionService;
        _timelineService = timelineService;
        _localPlayStore = localPlayStore;
        _recentReplayCache = recentReplayCache;
        _replayStorageService = replayStorageService;
        _replayLoader = replayLoader;
    }

    Core::Api::Paging::PagedResult<Data::PlayerPlay> PlayerPlaysService::GetPage(
        const std::string& playerId,
        Data::PlayerPlaysTab tab,
        int page,
        const std::string& search)
    {
        std::string targetId = !playerId.empty() ? playerId : (_gameSessionService ? _gameSessionService->GetLocalPlayerId() : "");
        if (targetId.empty())
        {
            throw std::runtime_error("Not signed in to ScoreSaber");
        }

        Core::Api::ScoreSaberApiClient apiClient;
        auto result = apiClient.GetPlayerPlays(targetId, tab, std::max(1, page), PageSize, search);
        bool isLocal = IsLocalPlayer(targetId);
        for (auto& play : result.items)
        {
            EnrichPlay(play, isLocal);
        }
        return result;
    }

    PlayReplaySource PlayerPlaysService::ReplaySource(const Data::PlayerPlay& play, const std::string& targetPlayerId) const
    {
        if (play.localRecord && _localPlayStore && _localPlayStore->HasReplay(play.localRecord.get()))
        {
            return PlayReplaySource::Local;
        }

        if (play.score.hasReplay)
        {
            return PlayReplaySource::Server;
        }

        std::string playerId = ResolvePlayerId(play, targetPlayerId);
        if (IsLocalPlayer(playerId) && _recentReplayCache && _recentReplayCache->Has(play.leaderboard, play.score))
        {
            return PlayReplaySource::Local;
        }

        if (play.score.personalBest && !playerId.empty() && _replayStorageService && _replayStorageService->LocalReplayExists(playerId, play.leaderboard))
        {
            return PlayReplaySource::Local;
        }

        return PlayReplaySource::None;
    }

    bool PlayerPlaysService::HasStats(const Data::PlayerPlay& play) const
    {
        return (play.localRecord && _localPlayStore && _localPlayStore->HasStats(play.localRecord.get())) ||
               (play.score.id > 0 && play.score.hasReplay);
    }

    std::optional<Core::Api::Generated::ScoreStatsResponse> PlayerPlaysService::GetScoreStats(const Data::PlayerPlay& play) const
    {
        if (!_localPlayStore)
        {
            return std::nullopt;
        }
        return _localPlayStore->ResolveScoreStats(&play.score, play.localRecord);
    }

    bool PlayerPlaysService::CanDownload(const Data::LeaderboardDetails& leaderboard) const
    {
        return Core::BeatSaver::BeatSaverService::IsDownloadableHash(leaderboard.songHash);
    }

    std::optional<ResolvedBeatmap> PlayerPlaysService::ResolveMap(const Data::LeaderboardDetails& leaderboard) const
    {
        if (!_timelineService)
        {
            return std::nullopt;
        }
        auto resolved = _timelineService->ResolveMap(leaderboard.songHash, leaderboard.BeatmapDifficulty(), leaderboard.CharacteristicName());
        if (!resolved.has_value())
        {
            return std::nullopt;
        }
        return ResolvedBeatmap{resolved->level, resolved->key};
    }

    std::optional<ResolvedBeatmap> PlayerPlaysService::DownloadAndResolveMap(
        const Data::LeaderboardDetails& leaderboard,
        std::function<void(const std::string&)> reportStatus,
        const Features::Live::CancellationToken& cancellationToken)
    {
        if (!_beatSaver) return std::nullopt;

        std::string hash = Trim(leaderboard.songHash);
        std::optional<Core::BeatSaver::BeatSaverMap> map;
        const Core::BeatSaver::BeatSaverVersion* version = nullptr;
        if (reportStatus) reportStatus("Downloading from BeatSaver...");

        try
        {
            map = _beatSaver->GetMapByHash(hash);
            version = _beatSaver->SelectVersion(&*map, hash);
        }
        catch (const Features::Live::OperationCanceledException&)
        {
            throw;
        }
        catch (const std::exception& ex)
        {
            INFO("BeatSaver metadata lookup failed for {}, falling back to CDN zip: {}", hash, ex.what());
        }

        _beatSaver->DownloadAndRefresh(hash, version, cancellationToken, [reportStatus]() {
            if (reportStatus) reportStatus("Refreshing songs...");
        });

        auto resolveOnMain = [this, &leaderboard]() -> std::optional<ResolvedBeatmap> {
            auto promise = std::make_shared<std::promise<std::optional<ResolvedBeatmap>>>();
            auto future = promise->get_future();
            SafePtr<PlayerPlaysService> self(this);
            Utils::Async::Main([self, leaderboard, promise]() {
                promise->set_value(self ? self->ResolveMap(leaderboard) : std::nullopt);
            });
            return future.get();
        };

        if (auto resolved = resolveOnMain(); resolved.has_value())
        {
            return resolved;
        }

        if (reportStatus) reportStatus("Refreshing songs...");
        _beatSaver->RefreshSongs(cancellationToken);
        return resolveOnMain();
    }

    bool PlayerPlaysService::StartReplay(const Data::PlayerPlay& play, const ResolvedBeatmap& map, std::string& outError)
    {
        if (!_replayLoader || !map.level)
        {
            outError = "Replay loader unavailable";
            return false;
        }

        std::optional<std::vector<char>> replayData;
        if (play.localRecord && _localPlayStore)
        {
            replayData = _localPlayStore->ReadReplay(play.localRecord.get());
        }

        if ((!replayData.has_value() || replayData->empty()) && play.score.hasReplay && play.score.id > 0)
        {
            try
            {
                Core::Api::ScoreSaberApiClient apiClient;
                auto bytes = apiClient.DownloadReplay(play.score.id);
                if (!bytes.empty()) replayData = std::move(bytes);
            }
            catch (const std::exception& ex)
            {
                INFO("Failed to download replay {}, checking local storage: {}", play.score.id, ex.what());
            }
        }

        if (!replayData.has_value() || replayData->empty())
        {
            std::string playerId = ResolvePlayerId(play, "");
            if (IsLocalPlayer(playerId) && _recentReplayCache)
            {
                replayData = _recentReplayCache->Read(play.leaderboard, play.score);
            }
            if ((!replayData.has_value() || replayData->empty()) && play.score.personalBest && !playerId.empty() && _replayStorageService)
            {
                replayData = _replayStorageService->ReadLocalReplay(playerId, play.leaderboard.songHash, map.key);
            }
        }

        if (!replayData.has_value() || replayData->empty())
        {
            outError = "Replay is no longer available";
            return false;
        }

        std::u16string playerName = play.score.leaderboardPlayerInfo.name.value_or(u"Player");
        _replayLoader->Load(*replayData, map.level, map.key, play.score.modifiers, playerName);
        return true;
    }

    void PlayerPlaysService::EnrichPlay(Data::PlayerPlay& play, bool isLocal)
    {
        if (isLocal && _localPlayStore)
        {
            auto matched = _localPlayStore->TryFindMatch(
                play.leaderboard.songHash,
                play.leaderboard.difficulty,
                play.leaderboard.gameMode,
                play.score);
            if (matched)
            {
                play.localRecord = matched;
                if (Core::Gameplay::FromString(play.score.playOutcome) != Core::Gameplay::ScoreSaberPlayOutcome::Clear &&
                    matched->partialAccuracy.has_value())
                {
                    play.displayAccuracy = *matched->partialAccuracy;
                    return;
                }
            }
        }

        if (_timelineService && Leaderboards::Services::BeatmapScoreTimelineService::NeedsPartialAccuracy(play.score))
        {
            try
            {
                if (auto partial = _timelineService->ComputePartialAccuracy(play.score, play.leaderboard); partial.has_value())
                {
                    play.displayAccuracy = *partial;
                }
            }
            catch (const std::exception& ex)
            {
                INFO("Failed to compute partial accuracy for {}: {}", play.leaderboard.songHash, ex.what());
            }
        }
    }

    std::string PlayerPlaysService::ResolvePlayerId(const Data::PlayerPlay& play, const std::string& targetPlayerId) const
    {
        if (play.score.leaderboardPlayerInfo.id.has_value() && !play.score.leaderboardPlayerInfo.id->empty())
        {
            return *play.score.leaderboardPlayerInfo.id;
        }
        if (!targetPlayerId.empty())
        {
            return targetPlayerId;
        }
        return _gameSessionService ? _gameSessionService->GetLocalPlayerId() : "";
    }

    bool PlayerPlaysService::IsLocalPlayer(const std::string& playerId) const
    {
        if (playerId.empty() || !_gameSessionService) return false;
        return playerId == _gameSessionService->GetLocalPlayerId();
    }
}
