#include <beatsaber-hook/shared/listw.hpp>
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"

using namespace GlobalNamespace;

namespace ScoreSaber::Data
{
    InternalLeaderboard::InternalLeaderboard(ListW<LeaderboardTableView::ScoreData*> _leaderboardItems,
                                             std::optional<LeaderboardSnapshot> _leaderboard,
                                             std::optional<LeaderboardMap> _leaderboardMap)
    {
        leaderboardItems = _leaderboardItems;
        leaderboard = _leaderboard;
        leaderboardMap = _leaderboardMap;
    }
    InternalLeaderboard::InternalLeaderboard() {}
}
