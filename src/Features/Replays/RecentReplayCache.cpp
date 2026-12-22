#include "Features/Replays/RecentReplayCache.hpp"

#include "Features/Replays/ReplayLimits.hpp"
#include "Services/FileService.hpp"
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include "static.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fmt/format.h>
#include <fstream>
#include <vector>

DEFINE_TYPE(ScoreSaber::ReplaySystem, RecentReplayCache);

namespace ScoreSaber::ReplaySystem
{
    namespace
    {
        std::string ToLower(std::string value)
        {
            for (char& c : value)
            {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return value;
        }
    }

    void RecentReplayCache::ctor(Core::Configuration::SettingsService* settings)
    {
        INVOKE_CTOR();
        _settings = settings;
    }

    std::string RecentReplayCache::CachePath() const
    {
        return ScoreSaber::Static::REPLAY_DIR + "/Recent";
    }

    std::string RecentReplayCache::PathFor(const Data::LeaderboardDetails& leaderboard, const Data::Score& score) const
    {
        return PathFor(leaderboard.songHash, leaderboard.difficulty, leaderboard.gameMode, score.baseScore);
    }

    std::string RecentReplayCache::PathFor(const std::string& songHash, int difficulty, const std::string& gameMode, int score) const
    {
        std::string safeHash = Services::FileService::SanitizeReplayFileNameComponent(ToLower(songHash), 80);
        std::string safeMode = Services::FileService::SanitizeReplayFileNameComponent(gameMode, 80);
        return fmt::format("{}/{}-{}-{}-{}.dat", CachePath(), safeHash, difficulty, safeMode, score);
    }

    std::optional<std::vector<char>> RecentReplayCache::Read(const Data::LeaderboardDetails& leaderboard, const Data::Score& score) const
    {
        std::string path = PathFor(leaderboard, score);
        if (!fileexists(path))
        {
            return std::nullopt;
        }

        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.good())
        {
            return std::nullopt;
        }
        auto size = file.tellg();
        if (size <= 0 || static_cast<size_t>(size) > ReplayLimits::MaxCompressedReplayBytes)
        {
            return std::nullopt;
        }
        std::vector<char> data(static_cast<size_t>(size));
        file.seekg(0);
        if (!file.read(data.data(), static_cast<std::streamsize>(data.size())))
        {
            return std::nullopt;
        }
        return data;
    }

    bool RecentReplayCache::Has(const Data::LeaderboardDetails& leaderboard, const Data::Score& score) const
    {
        return fileexists(PathFor(leaderboard, score));
    }
}
