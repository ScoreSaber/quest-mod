#pragma once

#include <cstdio>
#include <string>
#include <string_view>

namespace ScoreSaber::Core::Api::ScoreSaberUrls
{
    inline constexpr std::string_view WebsiteBaseUrl = "https://scoresaber.com";
    inline constexpr std::string_view LudusUrl = "wss://ludus-1.scoresaber.com/v1/connect";
    inline constexpr std::string_view RankingSystemWikiUrl = "https://wiki.scoresaber.com/ranking-system.html";

    inline std::string Player(std::string_view playerId)
    {
        return std::string(WebsiteBaseUrl) + "/u/" + std::string(playerId);
    }

    inline std::string QuestPairing()
    {
        return std::string(WebsiteBaseUrl) + "/quest/pair";
    }

    inline std::string Flag(std::string_view country)
    {
        if (country.size() != 2)
        {
            return "";
        }

        auto toLowerAscii = [](unsigned char c) -> int {
            if (c >= 'A' && c <= 'Z')
            {
                return c - 'A' + 'a';
            }
            if (c >= 'a' && c <= 'z')
            {
                return c;
            }
            return -1;
        };

        int first = toLowerAscii(static_cast<unsigned char>(country[0]));
        int second = toLowerAscii(static_cast<unsigned char>(country[1]));
        if (first < 0 || second < 0)
        {
            return "";
        }

        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%x-%x", 0x1F1E6 + (first - 'a'), 0x1F1E6 + (second - 'a'));
        return std::string(WebsiteBaseUrl) + "/twemoji/" + buffer + ".png";
    }
}
