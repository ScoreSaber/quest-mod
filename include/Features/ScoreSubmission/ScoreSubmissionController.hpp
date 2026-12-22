#pragma once
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/GameMode.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <GlobalNamespace/MultiplayerLevelScenesTransitionSetupData.hpp>
#include <GlobalNamespace/MultiplayerResultsData.hpp>
#include <GlobalNamespace/StandardLevelScenesTransitionSetupData.hpp>

#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/LeaderboardStatusController.hpp"
#include "Features/Leaderboards/Services/LeaderboardPlayerScoreCache.hpp"
#include "Features/Live/Compete/Services/CompeteGameplayState.hpp"
#include "Features/Live/Replay/LiveReplayStreamingService.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/ScoreSubmission/Services/ScoreSubmissionService.hpp"
#include "Features/ScoreSubmission/Services/ScoreSubmissionWorkflow.hpp"
#include <System/IDisposable.hpp>
#include <Zenject/IInitializable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <optional>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::ScoreSubmission,
    ScoreSubmissionController,
    System::Object,
    Zenject::IInitializable*,
    System::IDisposable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionWorkflow*, _submissionWorkflow);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionService*, _scoreSubmissionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::LeaderboardStatusController*, _leaderboardStatusController);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardPlayerScoreCache*, _playerScoreCache);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Live::Replay::LiveReplayStreamingService*, _liveReplayStreamingService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Live::Compete::Services::CompeteGameplayState*, _competeGameplayState);
    DECLARE_INSTANCE_FIELD_PRIVATE(bool, _isUploading);
    DECLARE_INSTANCE_FIELD_PRIVATE(int, _visibleUploadCount);
    DECLARE_CTOR(ctor,
                 ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionWorkflow* submissionWorkflow,
                 ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionService* scoreSubmissionService,
                 ScoreSaber::Features::Leaderboards::LeaderboardStatusController* leaderboardStatusController,
                 ScoreSaber::Features::Leaderboards::Services::LeaderboardPlayerScoreCache* playerScoreCache,
                 ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                 ScoreSaber::Features::Live::Replay::LiveReplayStreamingService* liveReplayStreamingService,
                 ScoreSaber::Features::Live::Compete::Services::CompeteGameplayState* competeGameplayState);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);
    void HandleLevelFinished(GlobalNamespace::GameMode gameMode,
                             GlobalNamespace::BeatmapLevel* beatmapLevel,
                             GlobalNamespace::BeatmapKey beatmapKey,
                             GlobalNamespace::LevelCompletionResults* levelCompletionResults,
                             bool practicing,
                             float playOutcomeTime);
    void SubmitScore(GlobalNamespace::BeatmapLevel* beatmapLevel,
                     GlobalNamespace::BeatmapKey beatmapKey,
                     GlobalNamespace::LevelCompletionResults* levelCompletionResults,
                     float playOutcomeTime,
                     std::optional<ScoreSaber::Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride,
                     bool visibleUpload);

  public:
    bool IsUploading() const;
    void HandleStandardLevelFinished(GlobalNamespace::StandardLevelScenesTransitionSetupData* transition, GlobalNamespace::LevelCompletionResults* levelCompletionResults);
    void HandleMultiplayerLevelFinished(GlobalNamespace::MultiplayerLevelScenesTransitionSetupData* transition, GlobalNamespace::MultiplayerResultsData* multiplayerResultsData);
};
