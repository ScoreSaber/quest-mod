#pragma once

#include "Features/Leaderboards/UI/ScoreDetails/ScoreInfoModal.hpp"
#include "Features/Replays/ReplayLoader.hpp"
#include <UnityEngine/MonoBehaviour.hpp>
#include <custom-types/shared/macros.hpp>

#include "Features/Leaderboards/Domain/ScoreMap.hpp"
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::CustomTypes::Components, LeaderboardScoreInfoButtonHandler, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(UnityW<ScoreSaber::UI::Other::ScoreInfoModal>, scoreInfoModal);

    public:
    void Setup(ScoreSaber::ReplaySystem::ReplayLoader* replayLoader);
    void set_scoreCollection(std::vector<ScoreSaber::Data::ScoreMap> scores);
    void ShowScoreInfoModal(int buttonIdx);

    private:
    std::vector<ScoreSaber::Data::ScoreMap> scores;
};
