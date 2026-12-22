#pragma once

#include "Features/Players/Domain/Badge.hpp"
#include "Features/Players/Domain/ScoreStats.hpp"

#include <optional>
#include <string>
#include <vector>

namespace ScoreSaber::Data
{
    struct Player
    {
        Player();
        Player(std::string _id);

        std::string id;
        std::u16string name;
        std::string plainName;
        std::string profilePicture;
        std::string country;
        double pp = 0.0;
        int rank = 0;
        int countryRank = 0;
        std::string role;
        std::vector<Badge> badges;
        std::vector<int> histories;
        std::optional<::ScoreSaber::Data::ScoreStats> scoreStats;
        int permissions = 0;
        bool banned = false;
        bool inactive = false;
        std::string bio;
        std::string createdAt;
        std::string lastSeenAt;
        int followers = 0;
        int following = 0;
    };
}
