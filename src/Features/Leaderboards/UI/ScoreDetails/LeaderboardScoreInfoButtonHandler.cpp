#include "Features/Leaderboards/UI/ScoreDetails/LeaderboardScoreInfoButtonHandler.hpp"
#include "Utils/UIUtils.hpp"

#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Transform.hpp>

#include <utility>

#include "Sprites.hpp"
#include "logging.hpp"

DEFINE_TYPE(ScoreSaber::CustomTypes::Components, LeaderboardScoreInfoButtonHandler);

using namespace UnityEngine;
using namespace UnityEngine::UI;

namespace ScoreSaber::CustomTypes::Components
{
    void LeaderboardScoreInfoButtonHandler::Setup(ScoreSaber::ReplaySystem::ReplayLoader* replayLoader)
    {
        scoreInfoModal = ScoreSaber::UI::Other::ScoreInfoModal::Create(transform, replayLoader);
    }

    void LeaderboardScoreInfoButtonHandler::set_scoreCollection(std::vector<ScoreSaber::Data::ScoreMap> _scores)
    {
        scores = std::move(_scores);
    }

    void LeaderboardScoreInfoButtonHandler::ShowScoreInfoModal(int buttonIdx)
    {
        if (scoreInfoModal && buttonIdx < scores.size())
        {
            scoreInfoModal->Show(scores.at(buttonIdx));
        }
    }
}
