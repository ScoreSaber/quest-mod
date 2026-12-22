#pragma once

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>

#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Core/ScoreSaberRuntimeInfo.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/ScoreSubmission/Domain/ScoreSaberUploadData.hpp"
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <optional>
#include <string>

namespace ScoreSaber::Features::ScoreSubmission::Services
{
    struct ScoreUploadPayload
    {
        std::string encryptedScoreData;
        std::string uploadVersionHash;
        int multipliedScore = 0;
        std::string serializedScoreData;
        ScoreSaber::Data::Private::ScoreSaberUploadData uploadData;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::ScoreSubmission::Services, ScoreUploadPayloadBuilder, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::ScoreSaberRuntimeInfo*, _runtimeInfo);
    DECLARE_CTOR(ctor,
                 ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                 ScoreSaber::Core::ScoreSaberRuntimeInfo* runtimeInfo);

  public:
    ScoreUploadPayload Build(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, GlobalNamespace::LevelCompletionResults* levelCompletionResults, float playOutcomeTime, std::optional<ScoreSaber::Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride);
    ScoreUploadPayload RebuildWithCurrentSession(const ScoreUploadPayload& payload);
    std::string GetVersionHash();
};
