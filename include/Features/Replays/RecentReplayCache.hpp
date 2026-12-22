#pragma once
#include <System/Object.hpp>

#include "Core/Configuration/SettingsService.hpp"
#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"

#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <optional>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem, RecentReplayCache, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Configuration::SettingsService*, _settings);
    DECLARE_CTOR(ctor, ScoreSaber::Core::Configuration::SettingsService* settings);

  public:
    std::optional<std::vector<char>> Read(const ScoreSaber::Data::LeaderboardDetails& leaderboard, const ScoreSaber::Data::Score& score) const;
    bool Has(const ScoreSaber::Data::LeaderboardDetails& leaderboard, const ScoreSaber::Data::Score& score) const;

  private:
    std::string CachePath() const;
    std::string PathFor(const ScoreSaber::Data::LeaderboardDetails& leaderboard, const ScoreSaber::Data::Score& score) const;
    std::string PathFor(const std::string& songHash, int difficulty, const std::string& gameMode, int score) const;
};
