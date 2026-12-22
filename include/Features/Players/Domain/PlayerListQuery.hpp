#pragma once

#include <optional>
#include <string>

namespace ScoreSaber::Data
{
    enum class PlayerQueryScope
    {
        Global,
        AroundPlayer,
        Friends,
        Country,
        Region,
        Countries,
    };

    struct PlayerListQuery
    {
        int page = 1;
        int limit = 8;
        PlayerQueryScope scope = PlayerQueryScope::Global;
        std::string countries;
        std::string search;
    };
}
