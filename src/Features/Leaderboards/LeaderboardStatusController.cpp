#include "Features/Leaderboards/LeaderboardStatusController.hpp"

#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"

DEFINE_TYPE(ScoreSaber::Features::Leaderboards, LeaderboardStatusController);

namespace ScoreSaber::Features::Leaderboards
{
    void LeaderboardStatusController::ctor()
    {
        INVOKE_CTOR();
    }

    void LeaderboardStatusController::ApplySubmissionStatus(ScoreSaber::Data::Private::ScoreSubmissionStatus status)
    {
        using ScoreSaber::Data::Private::ScoreUploadStatus;

        switch (status.status)
        {
            case ScoreUploadStatus::Packaging:
            case ScoreUploadStatus::Uploading:
            case ScoreUploadStatus::Retrying:
                UI::Other::ScoreSaberLeaderboardView::SetUploadState(true, false, "");
                return;
            case ScoreUploadStatus::Success:
                UI::Other::ScoreSaberLeaderboardView::SetUploadState(false, true, "");
                return;
            case ScoreUploadStatus::Error:
                UI::Other::ScoreSaberLeaderboardView::SetUploadState(false, false, "<color=#fc8181>" + status.message + "</color>");
                return;
            case ScoreUploadStatus::Done:
                return;
        }
    }
}
