#pragma once

#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <GlobalNamespace/MultiplayerLevelScenesTransitionSetupData.hpp>
#include <GlobalNamespace/MultiplayerResultsData.hpp>
#include <GlobalNamespace/StandardLevelScenesTransitionSetupData.hpp>

#include "Features/ScoreSubmission/Services/ScoreSubmissionRegistry.hpp"
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::ScoreSubmission::Services, ScoreSubmissionService, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionRegistry*, _registry);
    DECLARE_CTOR(ctor, ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionRegistry* registry);

  public:
    using StandardCallback = std::function<void(GlobalNamespace::StandardLevelScenesTransitionSetupData*, GlobalNamespace::LevelCompletionResults*)>;
    using MultiplayerCallback = std::function<void(GlobalNamespace::MultiplayerLevelScenesTransitionSetupData*, GlobalNamespace::MultiplayerResultsData*)>;

    void RegisterCallbacks(StandardCallback standardCallback, MultiplayerCallback multiplayerCallback);
    void ClearCallbacks();
    bool IsEnabled() const;
    void SetEnabled(bool enabled);
    void SuspendForReplay();
    void ResumeAfterReplay();
    void HandleStandardLevelFinished(GlobalNamespace::StandardLevelScenesTransitionSetupData* transition, GlobalNamespace::LevelCompletionResults* levelCompletionResults);
    void HandleMultiplayerLevelFinished(GlobalNamespace::MultiplayerLevelScenesTransitionSetupData* transition, GlobalNamespace::MultiplayerResultsData* multiplayerResultsData);

  private:
    bool ShouldHandle() const;

    StandardCallback _standardCallback;
    MultiplayerCallback _multiplayerCallback;
    bool _subscribed = true;
};
