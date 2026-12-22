#pragma once

#include "Features/Leaderboards/Domain/LeaderboardQuery.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/Realms/RealmSelection.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::Services, LeaderboardPlayerScoreCache, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Realms::RealmSelection*, _realms);
    DECLARE_CTOR(ctor, ScoreSaber::Features::Realms::RealmSelection* realms);

    mutable std::mutex _mutex;
    std::unordered_map<std::string, ScoreSaber::Data::Score> _scores;

  public:
    void Remember(const ScoreSaber::Data::LeaderboardQuery& query, const std::string& playerId, const std::optional<ScoreSaber::Data::Score>& score, std::optional<int> realmId = std::nullopt);
    bool TryGet(GlobalNamespace::BeatmapKey beatmapKey, const std::string& playerId, ScoreSaber::Data::Score& score) const;
};
