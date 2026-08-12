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
        int limit = 5;
        PlayerQueryScope scope = PlayerQueryScope::Global;
        std::string countries;
        std::optional<int> realmId;
    };
}
