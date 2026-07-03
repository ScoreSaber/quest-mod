#pragma once

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>

#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/Services/MaxScoreCache.hpp"
#include "Features/Leaderboards/Services/LeaderboardQueryService.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Replays/ReplayStorageService.hpp"
#include "Features/ScoreSubmission/Domain/ScoreUploadResult.hpp"
#include "Features/ScoreSubmission/Services/ScoreUploadPayloadBuilder.hpp"
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <optional>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::ScoreSubmission::Services, ScoreSubmissionWorkflow, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::ScoreSubmission::Services::ScoreUploadPayloadBuilder*, _payloadBuilder);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Utils::MaxScoreCache*, _maxScoreCache);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService*, _leaderboardQueryService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayStorageService*, _replayStorageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_CTOR(ctor,
                 ScoreSaber::Features::ScoreSubmission::Services::ScoreUploadPayloadBuilder* payloadBuilder,
                 ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
                 ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
                 ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                 ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService);

  public:
    using StatusChanged = std::function<void(ScoreSaber::Data::Private::ScoreSubmissionStatus)>;
    using Completed = std::function<void(ScoreSaber::Data::Private::ScoreUploadResult, bool statusVisible)>;

    void SubmitScore(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, GlobalNamespace::LevelCompletionResults* levelCompletionResults, float playOutcomeTime, std::optional<ScoreSaber::Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride, bool saveLocalReplay, StatusChanged statusChanged, Completed completed);
    void DiscardReplay();
    void WriteReplayOnly(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, GlobalNamespace::LevelCompletionResults* levelCompletionResults, float playOutcomeTime);
};
