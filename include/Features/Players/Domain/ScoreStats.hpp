#pragma once

#include <string>

namespace ScoreSaber::Data
{
    struct ScoreStats
    {
        ScoreStats();

        long totalScore = 0;
        long totalRankedScore = 0;
        double averageRankedAccuracy = 0.0;
        double weightedAverageAccuracy = 0.0;
        double completionAccuracy = 0.0;
        int totalPlayCount = 0;
        int totalPlayedLeaderboards = 0;
        int rankedPlayCount = 0;
        int replaysWatched = 0;
        int rankChange = 0;
        std::string deviceHmd;
        std::string deviceControllerLeft;
        std::string deviceControllerRight;
    };
}
