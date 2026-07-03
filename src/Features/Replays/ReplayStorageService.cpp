#include "Features/Replays/ReplayStorageService.hpp"

#include "Data/Private/Settings.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Replays/ReplayLimits.hpp"
#include "Services/FileService.hpp"
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include "static.hpp"
#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapDifficultySerializedMethods.hpp>
#include <fstream>

DEFINE_TYPE(ScoreSaber::ReplaySystem, ReplayStorageService);

namespace ScoreSaber::ReplaySystem
{
    namespace
    {
        std::string LegacyReplayPathFor(const std::string& replayFileName)
        {
            return ScoreSaber::Static::REPLAY_DIR + "/" + ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(replayFileName) + ".dat";
        }

        std::string LegacyReplayPathFor(const std::string& playerId, const std::string& songName, const std::string& songHash)
        {
            return ScoreSaber::Static::REPLAY_DIR + "/" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(playerId, 80) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(songName) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(songHash, 80) + ".dat";
        }

        std::string ReplayPathFor(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapKey beatmapKey)
        {
            std::string difficulty = GlobalNamespace::BeatmapDifficultySerializedMethods::SerializedName(beatmapKey.difficulty);
            std::string characteristic = beatmapKey.beatmapCharacteristic != nullptr ? (std::string)beatmapKey.beatmapCharacteristic->serializedName : "Unknown";
            return ScoreSaber::Static::REPLAY_DIR + "/" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(playerId, 80) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(songHash, 80) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(difficulty, 40) + "-" +
                   ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(characteristic, 80) + ".dat";
        }

        std::vector<std::string> GetReplayPaths(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName)
        {
            std::vector<std::string> paths;
            if (!score.leaderboardPlayerInfo.id.has_value())
            {
                return paths;
            }

            std::string playerId = score.leaderboardPlayerInfo.id.value();
            std::string songHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(beatmapKey);
            paths.push_back(ReplayPathFor(playerId, songHash, beatmapKey));

            if (!legacyReplayFileName.empty())
            {
                paths.push_back(LegacyReplayPathFor(legacyReplayFileName));
            }

            if (beatmapLevel != nullptr)
            {
                std::string songName = StringUtils::ReplaceInvalidChars(StringUtils::Truncate((std::string)beatmapLevel->songName, 155, false));
                paths.push_back(LegacyReplayPathFor(playerId, songName, songHash));
            }

            return paths;
        }
    }

    void ReplayStorageService::ctor()
    {
        INVOKE_CTOR();
    }

    bool ReplayStorageService::LocalReplayExists(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName)
    {
        return !GetExistingReplayPath(beatmapLevel, beatmapKey, score, legacyReplayFileName).empty();
    }

    std::optional<std::vector<char>> ReplayStorageService::ReadLocalReplay(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName)
    {
        std::string replayPath = GetExistingReplayPath(beatmapLevel, beatmapKey, score, legacyReplayFileName);
        if (replayPath.empty())
        {
            return std::nullopt;
        }

        std::ifstream replayFile(replayPath, std::ios::binary | std::ios::ate);
        if (!replayFile.good())
        {
            ERROR("Failed to open local replay: {:s}", replayPath.c_str());
            return std::nullopt;
        }

        auto fileEnd = replayFile.tellg();
        if (fileEnd == std::streampos(-1))
        {
            ERROR("Failed to measure local replay: {:s}", replayPath.c_str());
            return std::nullopt;
        }

        std::streamoff fileSize = fileEnd;
        if (fileSize < 0 || static_cast<std::size_t>(fileSize) > ReplayLimits::MaxCompressedReplayBytes)
        {
            ERROR("Local replay is too large: {:s}", replayPath.c_str());
            return std::nullopt;
        }

        std::vector<char> replayData(static_cast<std::size_t>(fileSize));
        replayFile.seekg(0);
        if (!replayData.empty() && !replayFile.read(replayData.data(), replayData.size()))
        {
            ERROR("Failed to read local replay: {:s}", replayPath.c_str());
            return std::nullopt;
        }

        return replayData;
    }

    void ReplayStorageService::SaveLocalReplay(const std::string& playerId, GlobalNamespace::BeatmapKey beatmapKey, const std::vector<char>& replay)
    {
        if (!ScoreSaber::Data::Private::Settings::saveLocalReplays || replay.empty())
        {
            return;
        }

        if (replay.size() > ReplayLimits::MaxCompressedReplayBytes)
        {
            ERROR("Not saving oversized local replay: {} bytes", replay.size());
            return;
        }

        try
        {
            ScoreSaber::Services::FileService::EnsurePaths();
            std::string songHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(beatmapKey);
            std::ofstream file(ReplayPathFor(playerId, songHash, beatmapKey), std::ios::binary);
            file.write(replay.data(), replay.size());
        }
        catch (const std::exception& exception)
        {
            ERROR("Failed to write local replay: {:s}", exception.what());
        }
    }

    std::string ReplayStorageService::GetReplayPath(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapKey beatmapKey)
    {
        return ReplayPathFor(playerId, songHash, beatmapKey);
    }

    std::string ReplayStorageService::GetExistingReplayPath(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName)
    {
        for (const auto& replayPath : GetReplayPaths(beatmapLevel, beatmapKey, score, legacyReplayFileName))
        {
            if (fileexists(replayPath))
            {
                return replayPath;
            }
        }

        return "";
    }
}
