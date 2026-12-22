#pragma once

#include <string>
#include <string_view>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    namespace ScoreAgeFormatter
    {
        std::string FormatAgo(std::string_view isoTimestamp);
        std::string FormatShortAgo(std::string_view isoTimestamp);
        std::string FormatCompactAge(std::string_view isoTimestamp);
    }
}
