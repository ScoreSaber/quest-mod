#pragma once

#include <string>

namespace ScoreSaber::Data
{
    struct LocalPlayerInfo
    {
        std::string nonce;
        std::string playerId;
        std::string playerName;
        std::string friends;
        int authType = 2;
    };
}
