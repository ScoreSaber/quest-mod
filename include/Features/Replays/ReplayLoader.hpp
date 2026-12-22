#pragma once
#include <System/Object.hpp>

#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Features/Replays/Format/ReplayFile.hpp"
#include "Features/Replays/Services/ReplayQueryService.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/EnvironmentsListModel.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <GlobalNamespace/MenuTransitionsHelper.hpp>
#include <GlobalNamespace/OverrideEnvironmentSettings.hpp>
#include <GlobalNamespace/PlayerData.hpp>
#include <GlobalNamespace/PlayerDataModel.hpp>
#include <GlobalNamespace/StandardLevelScenesTransitionSetupData.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <string>
#include <vector>

namespace ScoreSaber::ReplaySystem
{
    enum class ReplayLoadResult
    {
        Loaded,
        Missing,
        UnsupportedLegacy,
        InvalidData,
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem, ReplayLoader, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::PlayerDataModel*, _playerDataModel);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::MenuTransitionsHelper*, _menuTransitionsHelper);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::EnvironmentsListModel*, _environmentsListModel);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Services::ReplayQueryService*, _replayQueryService);

    DECLARE_CTOR(ctor,
                 GlobalNamespace::PlayerDataModel* playerDataModel,
                 GlobalNamespace::MenuTransitionsHelper* menuTransitionsHelper,
                 GlobalNamespace::EnvironmentsListModel* environmentsListModel,
                 ScoreSaber::ReplaySystem::Services::ReplayQueryService* replayQueryService);

    GlobalNamespace::OverrideEnvironmentSettings* ReplayEnvironmentSettings(GlobalNamespace::PlayerData* playerData,
                                                                            const ScoreSaber::Data::Private::Metadata& metadata,
                                                                            bool useRecordedPlayerSettings);

  public:
    void StartReplay(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey);
    void Load(const std::vector<char>& replayData,
              GlobalNamespace::BeatmapLevel* beatmapLevel,
              GlobalNamespace::BeatmapKey beatmapKey,
              std::string modifiers,
              std::u16string playerName);
    void Load(std::shared_ptr<ScoreSaber::Data::Private::ReplayFile> replayFile,
              GlobalNamespace::BeatmapLevel* beatmapLevel,
              GlobalNamespace::BeatmapKey beatmapKey,
              std::string modifiers,
              std::u16string playerName);
    void GetReplayData(GlobalNamespace::BeatmapLevel* beatmapLevel,
                       GlobalNamespace::BeatmapKey beatmapKey,
                       int leaderboardId,
                       std::string replayFileName,
                       ScoreSaber::Data::Score& score,
                       const std::function<void(ScoreSaber::ReplaySystem::ReplayLoadResult)>& finished,
                       std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord = nullptr,
                       std::optional<Data::LeaderboardDetails> leaderboard = std::nullopt);
};
