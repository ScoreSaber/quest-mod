#pragma once

#include <string>
#include <string_view>

namespace ScoreSaber::UI::Other::ScoreAgeFormatter
{
    std::string FormatAgo(std::string_view createdAt);
}
