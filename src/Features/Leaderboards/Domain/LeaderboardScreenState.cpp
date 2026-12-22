#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"

#include <utility>

namespace ScoreSaber::Data
{
    bool LeaderboardScreenState::IsLoaded() const
    {
        return status != LeaderboardScreenStatus::Loading;
    }

    LeaderboardScreenState LeaderboardScreenState::Loading(
        int page,
        bool canPage,
        GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope,
        bool filterAroundCountry,
        bool viewingPlayerPlays,
        PlayerPlaysViewOptions playerPlaysOptions)
    {
        LeaderboardScreenState state;
        state.status = LeaderboardScreenStatus::Loading;
        state.scope = scope;
        state.filterAroundCountry = filterAroundCountry;
        state.viewingPlayerPlays = viewingPlayerPlays;
        state.playerPlaysOptions = playerPlaysOptions;
        state.canPageUp = canPage && page > 1;
        state.canPageDown = canPage;
        return state;
    }

    LeaderboardScreenState LeaderboardScreenState::Loaded(
        InternalLeaderboard leaderboard,
        int playerScoreIndex,
        std::string rankedStatus,
        bool canPageUp,
        bool canPageDown,
        GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope,
        bool filterAroundCountry,
        bool viewingPlayerPlays,
        PlayerPlaysViewOptions playerPlaysOptions,
        int pageStartRank)
    {
        LeaderboardScreenState state;
        state.status = LeaderboardScreenStatus::Loaded;
        state.scope = scope;
        state.filterAroundCountry = filterAroundCountry;
        state.viewingPlayerPlays = viewingPlayerPlays;
        state.playerPlaysOptions = playerPlaysOptions;
        state.pageStartRank = pageStartRank;
        state.leaderboard = std::move(leaderboard);
        state.playerScoreIndex = playerScoreIndex;
        state.rankedStatus = std::move(rankedStatus);
        state.canPageUp = canPageUp;
        state.canPageDown = canPageDown;
        return state;
    }

    LeaderboardScreenState LeaderboardScreenState::Failed(
        LeaderboardScreenStatus status,
        std::string errorText,
        bool showRefreshButton,
        std::optional<InternalLeaderboard> leaderboard,
        std::string rankedStatus,
        bool canPageUp,
        bool canPageDown,
        GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope,
        bool filterAroundCountry,
        bool viewingPlayerPlays,
        PlayerPlaysViewOptions playerPlaysOptions,
        bool hasFilteredOutPlays)
    {
        LeaderboardScreenState state;
        state.status = status;
        state.scope = scope;
        state.filterAroundCountry = filterAroundCountry;
        state.viewingPlayerPlays = viewingPlayerPlays;
        state.playerPlaysOptions = playerPlaysOptions;
        state.hasFilteredOutPlays = hasFilteredOutPlays;
        state.leaderboard = std::move(leaderboard);
        state.rankedStatus = std::move(rankedStatus);
        state.errorText = std::move(errorText);
        state.showRefreshButton = showRefreshButton;
        state.canPageUp = canPageUp;
        state.canPageDown = canPageDown;
        return state;
    }
}
