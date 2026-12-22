#pragma once

#include "Features/ScoreSubmission/Domain/ScoreUploadResult.hpp"

#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards, LeaderboardStatusController, Il2CppObject) {
    DECLARE_CTOR(ctor);

  public:
    void ApplySubmissionStatus(ScoreSaber::Data::Private::ScoreSubmissionStatus status);
};
