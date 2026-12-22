#pragma once

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/Domain/LeaderboardPlayer.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ScoreSaber::Features::LocalPlays::Domain
{
    struct LocalPlayRecord
    {
        std::string playId;
        std::optional<int> serverScoreId;
        std::string playerId;
        std::string playerName;
        std::string createdAtUtc;
        std::string songHash;
        int difficulty = 0;
        std::string gameMode;
        std::string songName;
        std::string songSubName;
        std::string songAuthorName;
        std::string levelAuthorName;
        int bpm = 0;
        int unmodifiedScore = 0;
        int modifiedScore = 0;
        int fullMapMaxScore = 0;
        int maxScoreAtOutcome = 0;
        double fullMapAccuracy = 0.0;
        std::optional<double> partialAccuracy;
        std::vector<std::string> mods;
        int badCuts = 0;
        int missedNotes = 0;
        int maxCombo = 0;
        bool fullCombo = false;
        Core::Gameplay::ScoreSaberPlayOutcome playOutcome = Core::Gameplay::ScoreSaberPlayOutcome::Clear;
        double playOutcomeTime = 0.0;
        std::string deviceHmd;
        std::string deviceControllerLeft;
        std::string deviceControllerRight;
        std::string replayFileName;
        std::string statsFileName;
        bool uploaded = false;

        double DisplayAccuracy() const;
        Data::Score ToLeaderboardScore(const Data::LeaderboardPlayer* playerFallback = nullptr, bool hasReplayFile = false) const;
    };

    struct LocalLeaderboardPlaysFile
    {
        int version = 1;
        std::string songHash;
        int difficulty = 0;
        std::string gameMode;
        std::vector<LocalPlayRecord> plays;

        std::string ToJson() const;
        static std::optional<LocalLeaderboardPlaysFile> FromJson(std::string_view json);
    };

    struct LocalPlaySaveRequest
    {
        std::string playerId;
        std::string playerName;
        std::string songHash;
        int difficulty = 0;
        std::string gameMode;
        std::string songName;
        std::string songSubName;
        std::string songAuthorName;
        std::string levelAuthorName;
        int bpm = 0;
        int unmodifiedScore = 0;
        int modifiedScore = 0;
        int fullMapMaxScore = 0;
        int maxScoreAtOutcome = 0;
        std::vector<std::string> mods;
        int badCuts = 0;
        int missedNotes = 0;
        int maxCombo = 0;
        bool fullCombo = false;
        Core::Gameplay::ScoreSaberPlayOutcome playOutcome = Core::Gameplay::ScoreSaberPlayOutcome::Clear;
        double playOutcomeTime = 0.0;
        std::string deviceHmd;
        std::string deviceControllerLeft;
        std::string deviceControllerRight;
        std::vector<char> serializedReplay;
    };

    std::string ScoreStatsToJson(const Core::Api::Generated::ScoreStatsResponse& stats);
    int64_t ParseIsoTimestampSeconds(std::string_view isoUtc);
    std::string FormatUtcIsoNow();
    std::string FormatUtcCompactNow();
}
