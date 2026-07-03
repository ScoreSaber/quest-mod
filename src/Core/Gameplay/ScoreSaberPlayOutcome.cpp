#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"

using namespace GlobalNamespace;

namespace ScoreSaber::Core::Gameplay
{
    ScoreSaberPlayOutcome FromLevelCompletionResults(LevelCompletionResults* levelCompletionResults)
    {
        if (levelCompletionResults->levelEndStateType == LevelCompletionResults::LevelEndStateType::Failed)
        {
            return ScoreSaberPlayOutcome::Fail;
        }

        if (levelCompletionResults->levelEndAction == LevelCompletionResults::LevelEndAction::Restart)
        {
            return ScoreSaberPlayOutcome::Restart;
        }

        if (levelCompletionResults->levelEndAction == LevelCompletionResults::LevelEndAction::Quit)
        {
            return ScoreSaberPlayOutcome::Quit;
        }

        return ScoreSaberPlayOutcome::Clear;
    }

    std::string ToString(ScoreSaberPlayOutcome playOutcome)
    {
        switch (playOutcome)
        {
            case ScoreSaberPlayOutcome::Fail:
                return "FAIL";
            case ScoreSaberPlayOutcome::Quit:
                return "QUIT";
            case ScoreSaberPlayOutcome::Restart:
                return "RESTART";
            case ScoreSaberPlayOutcome::Clear:
            default:
                return "CLEAR";
        }
    }
}
