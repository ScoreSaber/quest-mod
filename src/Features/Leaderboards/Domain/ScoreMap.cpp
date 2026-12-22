#include "Features/Leaderboards/Domain/ScoreMap.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Services/FileService.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapDifficultySerializedMethods.hpp>

#include <cmath>
#include <utility>

namespace ScoreSaber::Data
{
    namespace
    {
        double RoundAccuracy(double value)
        {
            return std::round(value * 100.0) / 100.0;
        }

        std::string GetReplayFileName(LeaderboardInfoMap& parent, const Score& score)
        {
            std::string playerId = score.leaderboardPlayerInfo.id.value_or("");
            if (!parent.beatmapLevel || playerId.empty())
            {
                return "";
            }

            std::string levelHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(parent.beatmapKey);
            std::string characteristic = parent.beatmapKey.beatmapCharacteristic->serializedName;
            std::string songName = parent.beatmapLevel->songName;
            std::string difficultyName = GlobalNamespace::BeatmapDifficultySerializedMethods::SerializedName(parent.beatmapKey.difficulty);
            return ScoreSaber::Services::FileService::GetReplayFileName(levelHash, difficultyName, characteristic, playerId, songName);
        }
    }

    ScoreMap::ScoreMap(Score score,
                       LeaderboardInfoMap parent,
                       int maxScore,
                       ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                       std::optional<double> accuracyOverridePercent,
                       std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord,
                       bool isPlayerPlayHistory,
                       bool hasLocalPlayReplay)
        : score(std::move(score)),
          parent(std::move(parent)),
          localRecord(std::move(localRecord)),
          isPlayerPlayHistory(isPlayerPlayHistory)
    {
        modifierText = this->score.modifiers;
        if (accuracyOverridePercent.has_value())
        {
            accuracy = RoundAccuracy(*accuracyOverridePercent);
        }
        else
        {
            accuracy = maxScore > 0 ? RoundAccuracy((static_cast<double>(this->score.baseScore) / static_cast<double>(maxScore)) * 100.0) : 0.0;
        }
        replayFileName = GetReplayFileName(this->parent, this->score);
        bool storageHasReplay = replayStorageService &&
                                replayStorageService->LocalReplayExists(this->parent.beatmapLevel, this->parent.beatmapKey, this->score, replayFileName);
        hasLocalReplay = hasLocalPlayReplay ||
                         (!isPlayerPlayHistory && storageHasReplay) ||
                         (isPlayerPlayHistory && this->score.personalBest && storageHasReplay);
        if (hasLocalReplay)
        {
            this->score.hasReplay = true;
        }
    }

    bool ScoreMap::HasReplay() const
    {
        return score.hasReplay || hasLocalReplay;
    }
}
