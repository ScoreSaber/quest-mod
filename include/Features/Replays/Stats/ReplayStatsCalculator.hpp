#pragma once

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Features/Replays/Format/ReplayFile.hpp"

namespace ScoreSaber::ReplaySystem::Stats
{
    class ReplayStatsCalculator
    {
      public:
        static Core::Api::Generated::ScoreStatsResponse Calculate(const Data::Private::ReplayFile& replay);
    };
}
