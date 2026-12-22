#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"

#include <cctype>

using namespace GlobalNamespace;

namespace ScoreSaber::Core::Gameplay
{
    namespace
    {
        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }
    }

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

    ScoreSaberPlayOutcome FromString(std::string_view value)
    {
        if (EqualsIgnoreCase(value, "Fail")) return ScoreSaberPlayOutcome::Fail;
        if (EqualsIgnoreCase(value, "Quit")) return ScoreSaberPlayOutcome::Quit;
        if (EqualsIgnoreCase(value, "Restart")) return ScoreSaberPlayOutcome::Restart;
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
