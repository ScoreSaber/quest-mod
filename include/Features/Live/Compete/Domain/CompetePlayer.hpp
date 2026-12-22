#pragma once

#include <string>

namespace ScoreSaber::Features::Live::Compete::Domain
{
    struct CompetePlayer
    {
        std::string name;
        std::string status;
        std::string teamId;
        std::string rank;
        bool isLocalPlayer = false;
        std::string playerId;
        bool isBot = false;
        std::string avatarUrl;
        bool isActive = true;

        std::string DisplayName() const
        {
            return isBot ? name + " [BOT]" : name;
        }
    };
}
