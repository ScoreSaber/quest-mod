#include "Features/Replays/ReplayStorageService.hpp"

#include "Data/Private/Settings.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Replays/ReplayLimits.hpp"
#include "Services/FileService.hpp"
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include "static.hpp"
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
            std::string characteristic = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetCharacteristicName(beatmapKey);
            if (characteristic.empty())
            {
                characteristic = "Unknown";
            }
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

            if (beatmapLevel)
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

    bool ReplayStorageService::LocalReplayExists(const std::string& playerId, const ScoreSaber::Data::LeaderboardDetails& leaderboard)
    {
        if (playerId.empty() || leaderboard.songHash.empty())
        {
            return false;
        }
        std::string difficulty = GlobalNamespace::BeatmapDifficultySerializedMethods::SerializedName(leaderboard.BeatmapDifficulty());
        std::string characteristic = leaderboard.CharacteristicName();
        std::string path = ScoreSaber::Static::REPLAY_DIR + "/" +
                           ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(playerId, 80) + "-" +
                           ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(leaderboard.songHash, 80) + "-" +
                           ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(difficulty, 40) + "-" +
                           ScoreSaber::Services::FileService::SanitizeReplayFileNameComponent(characteristic, 80) + ".dat";
        return fileexists(path);
    }

    std::optional<std::vector<char>> ReplayStorageService::ReadLocalReplay(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapKey beatmapKey)
    {
        std::string replayPath = ReplayPathFor(playerId, songHash, beatmapKey);
        if (!fileexists(replayPath))
        {
            return std::nullopt;
        }
        std::ifstream replayFile(replayPath, std::ios::binary | std::ios::ate);
        if (!replayFile.good()) return std::nullopt;
        auto fileEnd = replayFile.tellg();
        if (fileEnd <= 0 || static_cast<std::size_t>(fileEnd) > ReplayLimits::MaxCompressedReplayBytes) return std::nullopt;
        std::vector<char> replayData(static_cast<std::size_t>(fileEnd));
        replayFile.seekg(0);
        if (!replayFile.read(replayData.data(), replayData.size())) return std::nullopt;
        return replayData;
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
