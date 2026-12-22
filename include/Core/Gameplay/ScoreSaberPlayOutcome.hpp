#pragma once

#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <string>
#include <string_view>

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
    ScoreSaberPlayOutcome FromString(std::string_view value);
    std::string ToString(ScoreSaberPlayOutcome playOutcome);
}
