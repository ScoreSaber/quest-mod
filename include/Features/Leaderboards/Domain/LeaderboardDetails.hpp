#pragma once

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"

#include <GlobalNamespace/BeatmapDifficulty.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace ScoreSaber::Data
{
    enum class LeaderboardStatus
    {
        Unranked,
        Ranked,
        Qualified,
        Loved,
    };

    struct LeaderboardDetails
    {
        int id = 0;
        std::string songHash;
        std::string songName;
        std::string songSubName;
        std::string songAuthorName;
        std::string levelAuthorName;
        std::string coverImage;
        int difficulty = 0;
        std::string difficultyRaw;
        std::string gameMode;
        int maxScore = 0;
        int plays = 0;
        int dailyPlays = 0;
        std::string createdAt;
        std::optional<std::string> rankedAt;
        std::optional<std::string> qualifiedAt;
        std::optional<std::string> lovedAt;
        LeaderboardStatus status = LeaderboardStatus::Unranked;
        bool positiveModifiers = false;
        double stars = 0.0;
        int realmId = 0;
        std::string realmName;

        GlobalNamespace::BeatmapDifficulty BeatmapDifficulty() const
        {
            return ScoreSaber::Utils::ScoreSaberBeatmapKey::ToBeatmapDifficulty(difficulty);
        }

        std::string CharacteristicName() const
        {
            return ScoreSaber::Utils::ScoreSaberBeatmapKey::ToCharacteristicName(gameMode);
        }
    };
}
