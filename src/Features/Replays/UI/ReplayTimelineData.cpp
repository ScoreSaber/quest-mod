#include "Features/Replays/UI/ReplayTimelineData.hpp"

#include <GlobalNamespace/BeatmapLevel.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayTimelineData);

namespace ScoreSaber::ReplaySystem::UI
{
    void ReplayTimelineData::ctor(
        ReplayPlaybackContext* replayContext,
        Playback::ReplayTimeSyncController* timeSync)
    {
        INVOKE_CTOR();
        _timeSync = timeSync;
        if (!replayContext) return;

        auto file = replayContext->GetReplayFile();
        _canPlayPastFail = replayContext->HasModifier("NF");
        if (auto* level = replayContext->GetBeatmapLevel())
        {
            _beatsPerMinute = level->beatsPerMinute;
        }

        if (file)
        {
            if (file->metadata)
            {
                _failTime = file->metadata->FailTime;
            }
            if (!file->poseKeyframes.empty())
            {
                _recordedEndTime = file->poseKeyframes.back().Time;
            }

            for (const auto& note : file->noteKeyframes)
            {
                if (note.EventType == Data::Private::NoteEventType::Miss || note.EventType == Data::Private::NoteEventType::BadCut)
                {
                    auto kind = note.EventType == Data::Private::NoteEventType::Miss ? TimelineMarkerKind::Miss : TimelineMarkerKind::BadCut;
                    int lane = std::clamp(note.TheNoteID.LineIndex, 0, 3) + 1;
                    _markers.push_back({kind, note.Time, lane});
                }
            }
            for (const auto& pause : file->pauseKeyframes)
            {
                _markers.push_back({TimelineMarkerKind::Pause, pause.Time, 0});
            }
            std::sort(_markers.begin(), _markers.end(), [](const TimelineMarker& a, const TimelineMarker& b) {
                return a.time < b.time;
            });
        }
    }

    float ReplayTimelineData::Duration() const
    {
        return _timeSync ? _timeSync->SongLength() : 0.0f;
    }

    float ReplayTimelineData::Limit() const
    {
        if (_failTime > 0.0f && !_canPlayPastFail)
        {
            return _failTime;
        }
        float duration = Duration();
        if (_recordedEndTime > 0.0f && _recordedEndTime < duration - 0.5f)
        {
            return _recordedEndTime;
        }
        return duration;
    }

    int ReplayTimelineData::Beat(float time) const
    {
        return static_cast<int>(std::floor(time * _beatsPerMinute / 60.0f));
    }

    std::string ReplayTimelineData::BeatLabel(int beat)
    {
        return fmt::format("Beat {}", beat);
    }

    std::string ReplayTimelineData::Clock(float seconds)
    {
        int total = std::max(0, static_cast<int>(seconds));
        return fmt::format("{}:{:02d}", total / 60, total % 60);
    }
}
