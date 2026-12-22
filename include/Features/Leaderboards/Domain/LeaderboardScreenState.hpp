#pragma once

#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"

#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>

#include <optional>
#include <string>

namespace ScoreSaber::Data
{
    enum class LeaderboardScreenStatus
    {
        Loading,
        Loaded,
        Empty,
        NoLeaderboard,
        NoPlayerScore,
        Error,
    };

    enum class PlayerPlaysSortField
    {
        Time,
        Accuracy,
    };

    struct PlayerPlaysFilter
    {
        bool clears = true;
        bool restarts = true;
        bool quits = true;
        bool fails = true;

        static PlayerPlaysFilter All() { return {true, true, true, true}; }

        int EnabledCount() const
        {
            return (clears ? 1 : 0) + (restarts ? 1 : 0) + (quits ? 1 : 0) + (fails ? 1 : 0);
        }

        bool Matches(Core::Gameplay::ScoreSaberPlayOutcome outcome) const
        {
            switch (outcome)
            {
                case Core::Gameplay::ScoreSaberPlayOutcome::Clear: return clears;
                case Core::Gameplay::ScoreSaberPlayOutcome::Restart: return restarts;
                case Core::Gameplay::ScoreSaberPlayOutcome::Quit: return quits;
                case Core::Gameplay::ScoreSaberPlayOutcome::Fail: return fails;
                default: return true;
            }
        }

        PlayerPlaysFilter With(
            std::optional<bool> nextClears = std::nullopt,
            std::optional<bool> nextRestarts = std::nullopt,
            std::optional<bool> nextQuits = std::nullopt,
            std::optional<bool> nextFails = std::nullopt) const
        {
            return {
                nextClears.value_or(clears),
                nextRestarts.value_or(restarts),
                nextQuits.value_or(quits),
                nextFails.value_or(fails)};
        }

        bool operator==(const PlayerPlaysFilter& other) const
        {
            return clears == other.clears && restarts == other.restarts && quits == other.quits && fails == other.fails;
        }
        bool operator!=(const PlayerPlaysFilter& other) const { return !(*this == other); }
    };

    struct PlayerPlaysViewOptions
    {
        PlayerPlaysSortField sortField = PlayerPlaysSortField::Time;
        bool sortDescending = true;
        PlayerPlaysFilter filter = PlayerPlaysFilter::All();

        static PlayerPlaysViewOptions Default() { return {}; }

        bool operator==(const PlayerPlaysViewOptions& other) const
        {
            return sortField == other.sortField && sortDescending == other.sortDescending && filter == other.filter;
        }
        bool operator!=(const PlayerPlaysViewOptions& other) const { return !(*this == other); }
    };

    struct LeaderboardScreenState
    {
        LeaderboardScreenStatus status = LeaderboardScreenStatus::Error;
        GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope::Global;
        bool filterAroundCountry = false;
        bool viewingPlayerPlays = false;
        PlayerPlaysViewOptions playerPlaysOptions = PlayerPlaysViewOptions::Default();
        int pageStartRank = 1;
        bool hasFilteredOutPlays = false;
        std::optional<InternalLeaderboard> leaderboard;
        int playerScoreIndex = -1;
        std::string rankedStatus;
        std::string errorText;
        bool showRefreshButton = true;
        bool canPageUp = false;
        bool canPageDown = false;

        bool IsLoaded() const;

        static LeaderboardScreenState Loading(
            int page,
            bool canPage,
            GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope::Global,
            bool filterAroundCountry = false,
            bool viewingPlayerPlays = false,
            PlayerPlaysViewOptions playerPlaysOptions = PlayerPlaysViewOptions::Default());

        static LeaderboardScreenState Loaded(
            InternalLeaderboard leaderboard,
            int playerScoreIndex,
            std::string rankedStatus,
            bool canPageUp,
            bool canPageDown,
            GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope::Global,
            bool filterAroundCountry = false,
            bool viewingPlayerPlays = false,
            PlayerPlaysViewOptions playerPlaysOptions = PlayerPlaysViewOptions::Default(),
            int pageStartRank = 1);

        static LeaderboardScreenState Failed(
            LeaderboardScreenStatus status,
            std::string errorText,
            bool showRefreshButton,
            std::optional<InternalLeaderboard> leaderboard,
            std::string rankedStatus,
            bool canPageUp,
            bool canPageDown,
            GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope::Global,
            bool filterAroundCountry = false,
            bool viewingPlayerPlays = false,
            PlayerPlaysViewOptions playerPlaysOptions = PlayerPlaysViewOptions::Default(),
            bool hasFilteredOutPlays = false);
    };
}
