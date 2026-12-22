#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"
#include "Features/Replays/ReplayPlaybackContext.hpp"

#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <string>
#include <vector>

namespace ScoreSaber::ReplaySystem::UI
{
    enum class TimelineMarkerKind
    {
        Miss,
        BadCut,
        Pause
    };

    struct TimelineMarker
    {
        TimelineMarkerKind kind;
        float time;
        int lane;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::UI, ReplayTimelineData, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController*, _timeSync);
    DECLARE_CTOR(ctor,
                 ScoreSaber::ReplaySystem::ReplayPlaybackContext* replayContext,
                 ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController* timeSync);

  public:
    const std::vector<TimelineMarker>& Markers() const { return _markers; }
    float FailTime() const { return _failTime; }
    float Duration() const;
    float Limit() const;
    int Beat(float time) const;

    static std::string BeatLabel(int beat);
    static std::string Clock(float seconds);

  private:
    std::vector<TimelineMarker> _markers;
    float _beatsPerMinute = 120.0f;
    float _failTime = 0.0f;
    float _recordedEndTime = 0.0f;
    bool _canPlayPastFail = false;
};
