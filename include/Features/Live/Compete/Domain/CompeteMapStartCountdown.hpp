#pragma once

#include <string>

namespace ScoreSaber::Features::Live::Compete::Domain
{
    struct CompeteMapStartCountdown
    {
        std::string matchId;
        int remainingSeconds = 0;
    };
}
