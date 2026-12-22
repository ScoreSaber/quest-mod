#include "Features/Leaderboards/Domain/LeaderboardMap.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"

#include <utility>

namespace ScoreSaber::Data
{
    LeaderboardInfoMap::LeaderboardInfoMap(LeaderboardDetails leaderboard, GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey)
        : leaderboard(std::move(leaderboard)),
          beatmapLevel(beatmapLevel),
          beatmapKey(beatmapKey),
          songHash(ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(beatmapKey))
    {
    }

    LeaderboardMap::LeaderboardMap(LeaderboardInfoMap info,
                                   std::vector<ScoreMap> scores,
                                   std::optional<ScoreMap> playerScore)
        : leaderboardInfo(std::move(info)),
          scores(std::move(scores)),
          playerScore(std::move(playerScore))
    {
    }

    LeaderboardMap::LeaderboardMap(const LeaderboardSnapshot& leaderboard,
                                   GlobalNamespace::BeatmapLevel* beatmapLevel,
                                   GlobalNamespace::BeatmapKey beatmapKey,
                                   int maxScore,
                                   ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService)
        : leaderboardInfo(leaderboard.leaderboard, beatmapLevel, beatmapKey)
    {
        scores.reserve(leaderboard.scores.items.size());
        for (auto const& score : leaderboard.scores.items)
        {
            scores.emplace_back(score, leaderboardInfo, maxScore, replayStorageService);
        }
        if (leaderboard.playerScore.has_value())
        {
            playerScore.emplace(*leaderboard.playerScore, leaderboardInfo, maxScore, replayStorageService);
        }
    }
}
