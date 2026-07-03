#pragma once

#include "Features/Leaderboards/Domain/LeaderboardQuery.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <optional>
#include <string>
#include <unordered_map>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::Services, LeaderboardPlayerScoreCache, Il2CppObject) {
    DECLARE_DEFAULT_CTOR();

    std::unordered_map<std::string, ScoreSaber::Data::Score> _scores;

  public:
    void Remember(const ScoreSaber::Data::LeaderboardQuery& query, const std::string& playerId, const std::optional<ScoreSaber::Data::Score>& score);
    bool TryGet(GlobalNamespace::BeatmapKey beatmapKey, const std::string& playerId, ScoreSaber::Data::Score& score) const;
};
