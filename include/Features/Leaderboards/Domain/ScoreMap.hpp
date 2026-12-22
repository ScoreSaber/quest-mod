#pragma once

#include "Features/Leaderboards/Domain/LeaderboardInfoMap.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Features/Replays/ReplayStorageService.hpp"

#include <memory>
#include <optional>
#include <string>

namespace ScoreSaber::Data
{
    struct ScoreMap
    {
        ScoreMap() = default;
        ScoreMap(Score score,
                 LeaderboardInfoMap parent,
                 int maxScore,
                 ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                 std::optional<double> accuracyOverridePercent = std::nullopt,
                 std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord = nullptr,
                 bool isPlayerPlayHistory = false,
                 bool hasLocalPlayReplay = false);

        Score score;
        LeaderboardInfoMap parent;
        std::string replayFileName;
        bool hasLocalReplay = false;
        double accuracy = 0.0;
        std::string modifierText;
        std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord;
        bool isPlayerPlayHistory = false;

        bool HasReplay() const;
    };
}
