#include "Features/Replays/Playback/ReplayCutEffects.hpp"

#include "Features/Replays/ReplayStateRegistry.hpp"

namespace
{
    bool reduceDebris = false;
}

namespace ScoreSaber::ReplaySystem::Playback::ReplayCutEffects
{
    void SetReduceDebris(bool value)
    {
        reduceDebris = value;
    }

    void Reset()
    {
        reduceDebris = false;
    }

    bool ShouldSuppressDebris()
    {
        return reduceDebris && ScoreSaber::ReplaySystem::ReplayStateRegistry::IsPlaybackEnabled();
    }
}
