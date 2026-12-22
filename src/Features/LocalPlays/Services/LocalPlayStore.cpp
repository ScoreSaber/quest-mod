#include "Features/LocalPlays/Services/LocalPlayStore.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Gameplay/ScoreSaberGameplayModifiers.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Replays/ReplayFileCodec.hpp"
#include "Features/Replays/Stats/ReplayStatsCalculator.hpp"
#include "Services/FileService.hpp"
#include "logging.hpp"
#include "static.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <thread>

DEFINE_TYPE(ScoreSaber::Features::LocalPlays::Services, LocalPlayStore);

namespace ScoreSaber::Features::LocalPlays::Services
{
    namespace
    {
        std::string ToLower(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return value;
        }

        std::string GeneratePlayId()
        {
            static thread_local std::mt19937_64 rng([] {
                std::random_device rd;
                std::seed_seq seq{rd(), rd(), rd(), rd()};
                return std::mt19937_64(seq);
            }());

            static constexpr char kHex[] = "0123456789abcdef";
            uint64_t hi = rng();
            uint64_t lo = rng();
            std::string out(32, '0');
            for (int i = 0; i < 16; ++i)
            {
                out[i] = kHex[(hi >> ((15 - i) * 4)) & 0xF];
                out[16 + i] = kHex[(lo >> ((15 - i) * 4)) & 0xF];
            }
            return out;
        }

        std::string BuildLeaderboardKey(const std::string& songHash, int difficulty, const std::string& gameMode)
        {
            return ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(ToLower(songHash), 80) + "-" +
                   std::to_string(difficulty) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(gameMode, 80);
        }

        std::string BuildReplayFileName(
            const Domain::LocalPlaySaveRequest& request,
            const std::string& compactTimestamp,
            const std::string& playId)
        {
            std::string playerId = request.playerId.empty() ? "local" : request.playerId;
            auto difficulty = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToBeatmapDifficulty(request.difficulty);
            std::string characteristic = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToCharacteristicName(request.gameMode);
            if (characteristic.empty())
            {
                characteristic = "Standard";
            }
            std::string shortId = playId.size() > 8 ? playId.substr(0, 8) : playId;
            return Core::Configuration::SettingsService::ReplayFileNameFor(
                playerId,
                request.songHash,
                difficulty,
                characteristic,
                compactTimestamp + "-" + shortId);
        }

        double ComputeFullMapAccuracy(const Domain::LocalPlaySaveRequest& request)
        {
            if (request.fullMapMaxScore <= 0)
            {
                return 0.0;
            }

            double modMultiplier = !request.mods.empty()
                ? Core::Gameplay::ScoreSaberGameplayModifiers::TotalMultiplierForCodes(request.mods, false)
                : 1.0;
            double adjustedMax = static_cast<double>(request.fullMapMaxScore) * modMultiplier;
            if (adjustedMax <= 0.0)
            {
                return 0.0;
            }

            int score = request.modifiedScore > 0 ? request.modifiedScore : request.unmodifiedScore;
            return static_cast<double>(score) / adjustedMax;
        }

        bool WriteTextAtomic(const std::string& path, const std::string& content)
        {
            std::string tempPath = path + ".tmp";
            {
                std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
                if (!out.is_open())
                {
                    return false;
                }
                out.write(content.data(), static_cast<std::streamsize>(content.size()));
                if (!out.good())
                {
                    return false;
                }
            }
            std::error_code ec;
            std::filesystem::rename(tempPath, path, ec);
            if (ec)
            {
                std::filesystem::remove(path, ec);
                ec.clear();
                std::filesystem::rename(tempPath, path, ec);
            }
            return !ec;
        }

        bool WriteBytesAtomic(const std::string& path, const std::vector<char>& content)
        {
            std::string tempPath = path + ".tmp";
            {
                std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
                if (!out.is_open())
                {
                    return false;
                }
                out.write(content.data(), static_cast<std::streamsize>(content.size()));
                if (!out.good())
                {
                    return false;
                }
            }
            std::error_code ec;
            std::filesystem::rename(tempPath, path, ec);
            if (ec)
            {
                std::filesystem::remove(path, ec);
                ec.clear();
                std::filesystem::rename(tempPath, path, ec);
            }
            return !ec;
        }

        std::vector<std::shared_ptr<Domain::LocalPlayRecord>> FilterByPlayer(
            const std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& plays,
            const std::string& playerId)
        {
            if (playerId.empty())
            {
                return plays;
            }

            std::vector<std::shared_ptr<Domain::LocalPlayRecord>> filtered;
            filtered.reserve(plays.size());
            for (const auto& play : plays)
            {
                if (play && (play->playerId.empty() || play->playerId == playerId))
                {
                    filtered.push_back(play);
                }
            }
            return filtered;
        }

        std::shared_ptr<Domain::LocalPlayRecord> MatchInCandidates(
            const std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& candidates,
            const Data::Score& score)
        {
            if (candidates.empty())
            {
                return nullptr;
            }

            if (score.id > 0)
            {
                for (const auto& candidate : candidates)
                {
                    if (candidate && candidate->serverScoreId.has_value() && *candidate->serverScoreId == score.id)
                    {
                        return candidate;
                    }
                }
            }

            auto scoreOutcome = Core::Gameplay::FromString(score.playOutcome);
            int64_t scoreTimestamp = Domain::ParseIsoTimestampSeconds(score.timeSet);

            std::shared_ptr<Domain::LocalPlayRecord> bestMatch;
            double bestDeltaSeconds = std::numeric_limits<double>::max();
            std::shared_ptr<Domain::LocalPlayRecord> uniqueExact;
            int exactCount = 0;

            for (const auto& candidate : candidates)
            {
                if (!candidate ||
                    candidate->unmodifiedScore != score.baseScore ||
                    candidate->playOutcome != scoreOutcome ||
                    candidate->maxCombo != score.maxCombo ||
                    candidate->missedNotes != score.missedNotes ||
                    candidate->badCuts != score.badCuts)
                {
                    continue;
                }

                exactCount++;
                uniqueExact = candidate;

                int64_t candidateTimestamp = Domain::ParseIsoTimestampSeconds(candidate->createdAtUtc);
                double deltaSeconds = scoreTimestamp > 0 && candidateTimestamp > 0
                    ? std::abs(static_cast<double>(candidateTimestamp - scoreTimestamp))
                    : 0.0;
                if (deltaSeconds <= 600.0 && deltaSeconds < bestDeltaSeconds)
                {
                    bestDeltaSeconds = deltaSeconds;
                    bestMatch = candidate;
                }
            }

            if (!bestMatch && exactCount == 1)
            {
                bestMatch = uniqueExact;
            }

            if (bestMatch && score.id > 0 && !bestMatch->serverScoreId.has_value())
            {
                bestMatch->serverScoreId = score.id;
            }

            return bestMatch;
        }
    }

    void LocalPlayStore::ctor(Core::Configuration::SettingsService* settings)
    {
        INVOKE_CTOR();
        _settings = settings;
    }

    std::string LocalPlayStore::LocalPlaysRoot() const
    {
        return Static::DATA_DIR + "/LocalPlays";
    }

    std::string LocalPlayStore::LeaderboardsDir() const
    {
        return LocalPlaysRoot() + "/Leaderboards";
    }

    std::string LocalPlayStore::StatsDir() const
    {
        return LocalPlaysRoot() + "/Stats";
    }

    std::string LocalPlayStore::LegacyPlayReplaysDir() const
    {
        std::string replayDir = _settings ? _settings->ReplayPath() : Static::REPLAY_DIR;
        return replayDir + "/Plays";
    }

    std::shared_ptr<Domain::LocalPlayRecord> LocalPlayStore::SavePlay(const Domain::LocalPlaySaveRequest& request)
    {
        if (request.songHash.empty())
        {
            return nullptr;
        }

        std::string playId = GeneratePlayId();
        std::string createdAtUtc = Domain::FormatUtcIsoNow();
        std::string compactTimestamp = Domain::FormatUtcCompactNow();

        std::string replayFileName;
        bool saveLocalReplays = _settings ? _settings->SaveLocalReplays() : false;
        if (saveLocalReplays && !request.serializedReplay.empty())
        {
            try
            {
                std::string replayDir = _settings ? _settings->ReplayPath() : Static::REPLAY_DIR;
                std::filesystem::create_directories(replayDir);
                replayFileName = BuildReplayFileName(request, compactTimestamp, playId);
                if (!WriteBytesAtomic(replayDir + "/" + replayFileName, request.serializedReplay))
                {
                    ERROR("Failed to write local play replay '{}'", playId);
                    replayFileName.clear();
                }
            }
            catch (const std::exception& ex)
            {
                ERROR("Failed to write local play replay '{}': {}", playId, ex.what());
                replayFileName.clear();
            }
        }

        int maxScoreAtOutcome = request.maxScoreAtOutcome > 0 ? request.maxScoreAtOutcome : request.fullMapMaxScore;
        double fullMapAccuracy = ComputeFullMapAccuracy(request);
        std::optional<double> partialAccuracy;
        if (request.playOutcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear && maxScoreAtOutcome > 0)
        {
            partialAccuracy = std::clamp(
                static_cast<double>(request.unmodifiedScore) / static_cast<double>(maxScoreAtOutcome),
                0.0,
                1.0);
        }

        auto record = std::make_shared<Domain::LocalPlayRecord>();
        record->playId = playId;
        record->playerId = request.playerId;
        record->playerName = request.playerName;
        record->createdAtUtc = createdAtUtc;
        record->songHash = request.songHash;
        record->difficulty = request.difficulty;
        record->gameMode = request.gameMode;
        record->songName = request.songName;
        record->songSubName = request.songSubName;
        record->songAuthorName = request.songAuthorName;
        record->levelAuthorName = request.levelAuthorName;
        record->bpm = request.bpm;
        record->unmodifiedScore = request.unmodifiedScore;
        record->modifiedScore = request.modifiedScore;
        record->fullMapMaxScore = request.fullMapMaxScore;
        record->maxScoreAtOutcome = maxScoreAtOutcome;
        record->fullMapAccuracy = fullMapAccuracy;
        record->partialAccuracy = partialAccuracy;
        record->mods = request.mods;
        record->badCuts = request.badCuts;
        record->missedNotes = request.missedNotes;
        record->maxCombo = request.maxCombo;
        record->fullCombo = request.fullCombo;
        record->playOutcome = request.playOutcome;
        record->playOutcomeTime = request.playOutcomeTime;
        record->deviceHmd = request.deviceHmd;
        record->deviceControllerLeft = request.deviceControllerLeft;
        record->deviceControllerRight = request.deviceControllerRight;
        record->replayFileName = replayFileName;
        record->uploaded = false;

        {
            std::lock_guard lock(_sync);
            auto& plays = LoadLeaderboardLocked(record->songHash, record->difficulty, record->gameMode);
            plays.insert(plays.begin(), record);
            PersistLeaderboardLocked(record->songHash, record->difficulty, record->gameMode, plays);
        }

        INFO("Saved local play {} (acc={:.2f}%, replay={})", playId, record->DisplayAccuracy() * 100.0, !replayFileName.empty());
        PlaySaved.Invoke(record);
        return record;
    }

    void LocalPlayStore::MarkUploaded(const std::shared_ptr<Domain::LocalPlayRecord>& record)
    {
        if (!record || record->uploaded)
        {
            return;
        }

        std::lock_guard lock(_sync);
        record->uploaded = true;
        PersistCachedLeaderboardLocked(*record);
    }

    std::vector<std::shared_ptr<Domain::LocalPlayRecord>> LocalPlayStore::GetLeaderboardPlays(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const std::string& playerId)
    {
        if (songHash.empty() || gameMode.empty())
        {
            return {};
        }

        std::lock_guard lock(_sync);
        const auto& plays = LoadLeaderboardLocked(songHash, difficulty, gameMode);
        return FilterByPlayer(plays, playerId);
    }

    std::shared_ptr<Domain::LocalPlayRecord> LocalPlayStore::TryFindMatch(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const Data::Score& score)
    {
        if (songHash.empty() || gameMode.empty())
        {
            return nullptr;
        }

        std::string playerId = score.leaderboardPlayerInfo.id.value_or("");
        auto candidates = GetLeaderboardPlays(songHash, difficulty, gameMode, playerId);
        return MatchInCandidates(candidates, score);
    }

    std::shared_ptr<Domain::LocalPlayRecord> LocalPlayStore::TryFindMatchCached(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const Data::Score& score)
    {
        if (songHash.empty() || gameMode.empty())
        {
            return nullptr;
        }

        std::string key = BuildLeaderboardKey(songHash, difficulty, gameMode);
        std::vector<std::shared_ptr<Domain::LocalPlayRecord>> candidates;
        {
            std::lock_guard lock(_sync);
            auto it = _leaderboardCache.find(key);
            if (it == _leaderboardCache.end())
            {
                return nullptr;
            }
            candidates = FilterByPlayer(it->second, score.leaderboardPlayerInfo.id.value_or(""));
        }
        return MatchInCandidates(candidates, score);
    }

    bool LocalPlayStore::HasReplay(const Domain::LocalPlayRecord* record) const
    {
        return !ResolveReplayPath(record).empty();
    }

    bool LocalPlayStore::HasCachedStats(const Domain::LocalPlayRecord* record) const
    {
        if (!record || record->statsFileName.empty())
        {
            return false;
        }
        std::error_code ec;
        return std::filesystem::exists(StatsDir() + "/" + record->statsFileName, ec);
    }

    bool LocalPlayStore::HasStats(const Domain::LocalPlayRecord* record) const
    {
        return HasCachedStats(record) || HasReplay(record);
    }

    std::optional<Core::Api::Generated::ScoreStatsResponse> LocalPlayStore::ReadCachedStats(const Domain::LocalPlayRecord* record)
    {
        if (!HasCachedStats(record))
        {
            return std::nullopt;
        }

        std::string statsPath = StatsDir() + "/" + record->statsFileName;
        try
        {
            std::ifstream in(statsPath, std::ios::binary);
            if (!in.is_open())
            {
                return std::nullopt;
            }
            std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            return Core::Api::Generated::ScoreStatsResponse::FromJson(json);
        }
        catch (const std::exception& ex)
        {
            INFO("Failed to read local score stats '{}': {}", statsPath, ex.what());
            return std::nullopt;
        }
    }

    std::optional<Core::Api::Generated::ScoreStatsResponse> LocalPlayStore::ResolveScoreStats(
        const Data::Score* score,
        const std::shared_ptr<Domain::LocalPlayRecord>& localRecord)
    {
        if (localRecord)
        {
            if (auto cached = ReadCachedStats(localRecord.get()); cached.has_value())
            {
                return cached;
            }
        }

        if (score && score->id > 0 && score->hasReplay)
        {
            try
            {
                Core::Api::ScoreSaberApiClient apiClient;
                return apiClient.GetScoreStats(score->id);
            }
            catch (const std::exception& ex)
            {
                if (!localRecord)
                {
                    throw;
                }
                INFO("Failed to load remote score stats for {}, computing from local replay: {}", score->id, ex.what());
            }
        }

        return localRecord ? ReadOrComputeStats(localRecord) : std::nullopt;
    }

    std::optional<std::vector<char>> LocalPlayStore::ReadReplay(const Domain::LocalPlayRecord* record)
    {
        std::string path = ResolveReplayPath(record);
        if (path.empty())
        {
            return std::nullopt;
        }

        try
        {
            std::ifstream in(path, std::ios::binary | std::ios::ate);
            if (!in.is_open())
            {
                return std::nullopt;
            }
            auto size = in.tellg();
            if (size <= 0)
            {
                return std::nullopt;
            }
            in.seekg(0, std::ios::beg);
            std::vector<char> bytes(static_cast<size_t>(size));
            in.read(bytes.data(), size);
            return bytes;
        }
        catch (const std::exception& ex)
        {
            INFO("Failed to read local play replay '{}': {}", path, ex.what());
            return std::nullopt;
        }
    }

    std::optional<Core::Api::Generated::ScoreStatsResponse> LocalPlayStore::ReadOrComputeStats(
        const std::shared_ptr<Domain::LocalPlayRecord>& record)
    {
        if (!record)
        {
            return std::nullopt;
        }

        if (auto cached = ReadCachedStats(record.get()); cached.has_value())
        {
            return cached;
        }

        auto replayBytes = ReadReplay(record.get());
        if (!replayBytes.has_value() || replayBytes->empty())
        {
            return std::nullopt;
        }

        auto replayFile = ReplaySystem::ReplayFileCodec::Read(*replayBytes);
        if (!replayFile)
        {
            return std::nullopt;
        }

        auto computed = ReplaySystem::Stats::ReplayStatsCalculator::Calculate(*replayFile);
        if (!record->playId.empty())
        {
            std::string statsFileName = record->playId + ".json";
            if (TryWriteStatsBlob(statsFileName, computed))
            {
                std::lock_guard lock(_sync);
                record->statsFileName = statsFileName;
                PersistCachedLeaderboardLocked(*record);
            }
        }
        return computed;
    }

    std::string LocalPlayStore::ResolveReplayPath(const Domain::LocalPlayRecord* record) const
    {
        if (!record || record->replayFileName.empty())
        {
            return {};
        }

        std::error_code ec;
        std::string replayDir = _settings ? _settings->ReplayPath() : Static::REPLAY_DIR;
        std::string directPath = replayDir + "/" + record->replayFileName;
        if (std::filesystem::exists(directPath, ec))
        {
            return directPath;
        }

        std::string legacyPath = LegacyPlayReplaysDir() + "/" + record->replayFileName;
        if (std::filesystem::exists(legacyPath, ec))
        {
            return legacyPath;
        }

        return {};
    }

    bool LocalPlayStore::TryWriteStatsBlob(const std::string& statsFileName, const Core::Api::Generated::ScoreStatsResponse& stats)
    {
        try
        {
            std::filesystem::create_directories(StatsDir());
            return WriteTextAtomic(StatsDir() + "/" + statsFileName, Domain::ScoreStatsToJson(stats));
        }
        catch (const std::exception& ex)
        {
            INFO("Failed to write local score stats '{}': {}", statsFileName, ex.what());
            return false;
        }
    }

    std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& LocalPlayStore::LoadLeaderboardLocked(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode)
    {
        std::string key = BuildLeaderboardKey(songHash, difficulty, gameMode);
        auto it = _leaderboardCache.find(key);
        if (it != _leaderboardCache.end())
        {
            return it->second;
        }

        std::vector<std::shared_ptr<Domain::LocalPlayRecord>> list;
        std::string path = LeaderboardsDir() + "/" + key + ".json";
        std::error_code ec;
        if (std::filesystem::exists(path, ec))
        {
            try
            {
                std::ifstream in(path, std::ios::binary);
                if (in.is_open())
                {
                    std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                    if (auto parsed = Domain::LocalLeaderboardPlaysFile::FromJson(json); parsed.has_value())
                    {
                        for (auto& play : parsed->plays)
                        {
                            list.push_back(std::make_shared<Domain::LocalPlayRecord>(std::move(play)));
                        }
                        std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
                            return Domain::ParseIsoTimestampSeconds(a->createdAtUtc) > Domain::ParseIsoTimestampSeconds(b->createdAtUtc);
                        });
                    }
                }
            }
            catch (const std::exception& ex)
            {
                INFO("Failed to load local plays file '{}': {}", path, ex.what());
            }
        }

        auto [inserted, _] = _leaderboardCache.emplace(key, std::move(list));
        return inserted->second;
    }

    void LocalPlayStore::PersistCachedLeaderboardLocked(const Domain::LocalPlayRecord& record)
    {
        std::string key = BuildLeaderboardKey(record.songHash, record.difficulty, record.gameMode);
        auto it = _leaderboardCache.find(key);
        if (it != _leaderboardCache.end())
        {
            PersistLeaderboardLocked(record.songHash, record.difficulty, record.gameMode, it->second);
        }
    }

    void LocalPlayStore::PersistLeaderboardLocked(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& plays)
    {
        try
        {
            std::filesystem::create_directories(LeaderboardsDir());
            std::string key = BuildLeaderboardKey(songHash, difficulty, gameMode);
            Domain::LocalLeaderboardPlaysFile payload;
            payload.version = 1;
            payload.songHash = songHash;
            payload.difficulty = difficulty;
            payload.gameMode = gameMode;
            payload.plays.reserve(plays.size());
            for (const auto& play : plays)
            {
                if (play)
                {
                    payload.plays.push_back(*play);
                }
            }
            WriteTextAtomic(LeaderboardsDir() + "/" + key + ".json", payload.ToJson());
        }
        catch (const std::exception& ex)
        {
            ERROR("Failed to persist local plays for {}: {}", songHash, ex.what());
        }
    }
}
