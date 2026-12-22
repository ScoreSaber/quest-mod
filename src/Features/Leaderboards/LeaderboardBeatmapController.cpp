#include "Features/Leaderboards/LeaderboardBeatmapController.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"

DEFINE_TYPE(ScoreSaber::Features::Leaderboards, LeaderboardBeatmapController);

namespace ScoreSaber::Features::Leaderboards
{
    void LeaderboardBeatmapController::ctor(Services::LeaderboardScreenSession* leaderboardSession)
    {
        INVOKE_CTOR();
        _leaderboardSession = leaderboardSession;
    }

    void LeaderboardBeatmapController::OnLeaderboardSet(GlobalNamespace::BeatmapKey beatmapKey)
    {
        if (!ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(beatmapKey))
        {
            _leaderboardSession->ClearBeatmap();
            return;
        }

        _leaderboardSession->SetBeatmap(beatmapKey);
    }
}
