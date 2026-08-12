#pragma once

#include "Features/Replays/Playback/NotePlayer.hpp"
#include "Utils/SafePtr.hpp"

namespace ScoreSaber::ReplaySystem::Playback::ReplayPlaybackRegistry
{
    void SetNotePlayer(NotePlayer* notePlayer);
    NotePlayer* GetNotePlayer();
    void Clear();
}
