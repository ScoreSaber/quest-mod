#pragma once

#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <string>

namespace ScoreSaber::Core::Gameplay
{
    enum class ScoreSaberPlayOutcome
    {
        Clear,
        Fail,
        Quit,
        Restart,
    };

    ScoreSaberPlayOutcome FromLevelCompletionResults(GlobalNamespace::LevelCompletionResults* levelCompletionResults);
    std::string ToString(ScoreSaberPlayOutcome playOutcome);
}
