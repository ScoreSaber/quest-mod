#pragma once

#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/Replays/ReplayStorageService.hpp"
#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <optional>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::Services, ReplayQueryService, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::ReplayStorageService*, _replayStorageService);
    DECLARE_CTOR(ctor, ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService);

  public:
    std::optional<std::vector<char>> GetReplayData(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const ScoreSaber::Data::Score& score, const std::string& legacyReplayFileName = "");
};
