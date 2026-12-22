#pragma once

#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"

#include <memory>

namespace ScoreSaber::Data
{
    enum class PlayerPlaysTab
    {
        Top,
        Recent,
        All,
    };

    struct PlayerPlay
    {
        Score score;
        LeaderboardDetails leaderboard;
        double displayAccuracy = 0.0;
        std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord;
    };
}
