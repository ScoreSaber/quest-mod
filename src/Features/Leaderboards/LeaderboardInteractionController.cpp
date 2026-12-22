#include "Features/Leaderboards/LeaderboardInteractionController.hpp"

DEFINE_TYPE(ScoreSaber::Features::Leaderboards, LeaderboardInteractionController);

namespace ScoreSaber::Features::Leaderboards
{
    void LeaderboardInteractionController::ctor(Services::LeaderboardScreenSession* leaderboardSession)
    {
        INVOKE_CTOR();
        _leaderboardSession = leaderboardSession;
    }

    void LeaderboardInteractionController::SelectScope(GlobalNamespace::PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry)
    {
        _leaderboardSession->SelectScope(scope, filterAroundCountry);
    }

    void LeaderboardInteractionController::TogglePlayerPlays()
    {
        _leaderboardSession->TogglePlayerPlays();
    }

    void LeaderboardInteractionController::TogglePlayerPlaysSort(Data::PlayerPlaysSortField field)
    {
        _leaderboardSession->TogglePlayerPlaysSort(field);
    }

    void LeaderboardInteractionController::SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter)
    {
        _leaderboardSession->SetPlayerPlaysFilter(filter);
    }

    void LeaderboardInteractionController::PageUp()
    {
        _leaderboardSession->PageUp();
    }

    void LeaderboardInteractionController::PageDown()
    {
        _leaderboardSession->PageDown();
    }
}
