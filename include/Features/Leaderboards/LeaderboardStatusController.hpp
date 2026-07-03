#pragma once

#include "Features/Leaderboards/LeaderboardPresentationController.hpp"
#include "Features/ScoreSubmission/Domain/ScoreUploadResult.hpp"

#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards, LeaderboardStatusController, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::LeaderboardPresentationController*, _presentationController);
    DECLARE_CTOR(ctor, ScoreSaber::Features::Leaderboards::LeaderboardPresentationController* presentationController);

  public:
    void ApplySubmissionStatus(ScoreSaber::Data::Private::ScoreSubmissionStatus status);
};
