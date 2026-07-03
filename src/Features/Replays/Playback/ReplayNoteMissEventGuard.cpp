#include "Features/Replays/Playback/ReplayNoteMissEventGuard.hpp"

#include <unordered_set>

namespace
{
    std::unordered_set<GlobalNamespace::NoteController*> allowedReplayMisses;
}

namespace ScoreSaber::ReplaySystem::Playback::ReplayNoteMissEventGuard
{
    void Allow(GlobalNamespace::NoteController* noteController)
    {
        if (noteController != nullptr)
        {
            allowedReplayMisses.insert(noteController);
        }
    }

    void Clear(GlobalNamespace::NoteController* noteController)
    {
        if (noteController != nullptr)
        {
            allowedReplayMisses.erase(noteController);
        }
    }

    bool IsAllowed(GlobalNamespace::NoteController* noteController)
    {
        return noteController != nullptr && allowedReplayMisses.contains(noteController);
    }
}
