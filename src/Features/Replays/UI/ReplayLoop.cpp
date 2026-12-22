#include "Features/Replays/UI/ReplayLoop.hpp"

#include <algorithm>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayLoop);

namespace ScoreSaber::ReplaySystem::UI
{
    namespace
    {
        constexpr float DefaultLength = 10.0f;
        constexpr float MinLength = 1.0f;
    }

    void ReplayLoop::ctor(Playback::ReplayTimeSyncController* timeSync, ReplayTimelineData* timeline)
    {
        INVOKE_CTOR();
        _timeSync = timeSync;
        _timeline = timeline;
    }

    void ReplayLoop::Tick()
    {
        if (_active && _timeSync && _timeSync->SongTime() >= _end)
        {
            _timeSync->OverrideTime(_start);
        }
    }

    void ReplayLoop::Toggle()
    {
        if (_active)
        {
            _active = false;
            return;
        }
        if (!_timeline || !_timeSync) return;

        float limit = _timeline->Limit();
        if (limit <= MinLength) return;

        _active = true;
        _start = std::clamp(_timeSync->SongTime(), 0.0f, limit - MinLength);
        _end = std::min(_start + DefaultLength, limit);
    }

    void ReplayLoop::SetStart(float time)
    {
        if (!_timeline) return;
        float max = std::max(0.0f, std::min(_end, _timeline->Limit()) - MinLength);
        _start = std::clamp(time, 0.0f, max);
    }

    void ReplayLoop::SetEnd(float time)
    {
        if (!_timeline) return;
        float limit = std::max(0.0f, _timeline->Limit());
        float min = std::min(_start + MinLength, limit);
        _end = std::clamp(time, min, limit);
    }
}
