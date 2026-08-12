#pragma once

namespace ScoreSaber::ReplaySystem::Playback::ReplayCutEffects
{
    void SetReduceDebris(bool value);
    void Reset();
    bool ShouldSuppressDebris();
}
