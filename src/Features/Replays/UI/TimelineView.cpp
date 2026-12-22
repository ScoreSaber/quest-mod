#include "Features/Replays/UI/TimelineView.hpp"

#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include <UnityEngine/EventSystems/RaycastResult.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/Vector3.hpp>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, TimelinePointer);

namespace ScoreSaber::ReplaySystem::UI
{
    using namespace Features::Leaderboards::UI;

    namespace
    {
        constexpr int Lanes = 4;
        const UnityEngine::Color PlayheadColor{0.3f, 0.86f, 0.42f, 1.0f};
        const UnityEngine::Color MissColor{1.0f, 1.0f, 1.0f, 1.0f};
        const UnityEngine::Color BadCutColor{1.0f, 0.25f, 0.25f, 1.0f};
        const UnityEngine::Color PauseColor{0.2f, 0.95f, 0.95f, 1.0f};
    }

    TimelineView::TimelineView(
        UnityEngine::RectTransform* host,
        float height,
        float line,
        float radius,
        ReplayTimelineData* data,
        ReplayUISprites* sprites,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        Core::Presentation::UIAnimator* animator)
        : _data(data)
        , _animator(animator)
        , _handleGrab(height * 0.45f)
    {
        auto* whitePixel = Core::Presentation::ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.pixel.png");
        _root = UIElements::CreateFreeRect(host, "Timeline");

        auto* track = Fill(_root.ptr(), "Track", {0.2f, 0.2f, 0.21f, 0.45f}, whitePixel);
        if (materials) materials->ConfigureRoundedRect(track, radius);
        track->set_raycastTarget(true);

        auto* border = Fill(_root.ptr(), "Border", LeaderboardStyle::Hairline, whitePixel);
        if (materials) materials->ConfigureOutlinedRect(border, radius);

        _played = Fill(_root.ptr(), "Played", {1.0f, 1.0f, 1.0f, 0.05f}, whitePixel)->get_rectTransform().ptr();

        for (int lane = 1; lane < Lanes; ++lane)
        {
            auto divider = Fill(_root.ptr(), "Lane", LeaderboardStyle::Hairline, whitePixel)->get_rectTransform();
            float y = static_cast<float>(lane) / static_cast<float>(Lanes);
            divider->set_anchorMin({0.0f, y});
            divider->set_anchorMax({1.0f, y});
            divider->set_sizeDelta({-radius, line});
        }

        auto failShade = Fill(_root.ptr(), "FailShade", {0.6f, 0.08f, 0.1f, 0.28f}, whitePixel)->get_rectTransform();
        auto failLine = Fill(failShade.ptr(), "FailLine", LeaderboardStyle::Negative, whitePixel)->get_rectTransform();
        failLine->set_anchorMax({0.0f, 1.0f});
        failLine->set_sizeDelta({line * 2.0f, 0.0f});

        _loopRegion = Fill(_root.ptr(), "Loop", LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.14f), whitePixel)->get_rectTransform().ptr();
        _loopStart = Handle("LoopStart", height, line, whitePixel);
        _loopEnd = Handle("LoopEnd", height, line, whitePixel);
        _loopRegion->get_gameObject()->SetActive(false);
        _loopStart->get_gameObject()->SetActive(false);
        _loopEnd->get_gameObject()->SetActive(false);

        auto* markerLayer = UIElements::CreateFreeRect(_root.ptr(), "Markers");
        float markerSize = height / static_cast<float>(Lanes) * 0.9f;
        if (data)
        {
            for (const auto& marker : data->Markers())
            {
                auto* dot = UIElements::CreateImage(markerLayer, "Marker", {0.0f, 0.0f}, {markerSize, markerSize});
                dot->set_sprite(whitePixel);
                if (materials) materials->ConfigureRoundedRect(dot, Core::Presentation::ScoreSaberUIMaterials::CapsuleRadius(markerSize));
                dot->set_color({0.16f, 0.16f, 0.17f, 0.95f});
                float y = marker.lane == 0 ? 0.5f : 1.0f - (static_cast<float>(std::clamp(marker.lane, 1, Lanes)) - 0.5f) / static_cast<float>(Lanes);
                auto dotRect = dot->get_rectTransform();
                UnityEngine::Vector2 anchor{Progress(marker.time), y};
                dotRect->set_anchorMin(anchor);
                dotRect->set_anchorMax(anchor);
                dotRect->set_anchoredPosition({0.0f, 0.0f});

                auto* glyph = UIElements::CreateImage(dotRect.ptr(), "Glyph", {0.0f, 0.0f}, {markerSize * 0.72f, markerSize * 0.72f});
                if (sprites)
                {
                    switch (marker.kind)
                    {
                        case TimelineMarkerKind::Miss:
                            glyph->set_sprite(sprites->Miss());
                            glyph->set_color(MissColor);
                            break;
                        case TimelineMarkerKind::BadCut:
                            glyph->set_sprite(sprites->BadCut());
                            glyph->set_color(BadCutColor);
                            break;
                        default:
                            glyph->set_sprite(sprites->PauseMarker());
                            glyph->set_color(PauseColor);
                            break;
                    }
                }
                glyph->set_preserveAspect(true);
            }
        }

        _playhead = Fill(_root.ptr(), "Playhead", PlayheadColor, whitePixel)->get_rectTransform().ptr();
        _playhead->set_sizeDelta({line * 2.0f, 0.0f});

        bool failed = data && data->FailTime() > 0.0f;
        failShade->get_gameObject()->SetActive(failed);
        if (failed)
        {
            failShade->set_anchorMin({Progress(data->FailTime()), 0.0f});
        }
    }

    void TimelineView::SetTime(float time)
    {
        float progress = Progress(time);
        if (progress == _shownProgress) return;
        _shownProgress = progress;
        if (_played) _played->set_anchorMax({progress, 1.0f});
        if (_playhead)
        {
            _playhead->set_anchorMin({progress, 0.0f});
            _playhead->set_anchorMax({progress, 1.0f});
        }
    }

    void TimelineView::SetLoop(ReplayLoop* loop)
    {
        if (!loop) return;
        bool active = loop->Active();
        if (active != _loopShown)
        {
            std::array<UnityEngine::RectTransform*, 3> parts = {_loopRegion.ptr(), _loopStart.ptr(), _loopEnd.ptr()};
            for (auto* part : parts)
            {
                if (!part) continue;
                part->get_gameObject()->SetActive(active);
                if (active && _animator)
                {
                    _animator->Fade(part, 0.0f, 1.0f, Core::Presentation::UIAnimator::Standard, part == _loopRegion.ptr() ? 0.0f : 0.08f);
                }
            }
            _loopShown = active;
        }

        std::pair<float, float> range{loop->Start(), loop->End()};
        if (!active || (_shownLoop.has_value() && *_shownLoop == range)) return;

        _shownLoop = range;
        float start = Progress(loop->Start());
        float end = Progress(loop->End());
        if (_loopRegion)
        {
            _loopRegion->set_anchorMin({start, 0.0f});
            _loopRegion->set_anchorMax({end, 1.0f});
        }
        if (_loopStart)
        {
            _loopStart->set_anchorMin({start, 0.5f});
            _loopStart->set_anchorMax({start, 0.5f});
        }
        if (_loopEnd)
        {
            _loopEnd->set_anchorMin({end, 0.5f});
            _loopEnd->set_anchorMax({end, 0.5f});
        }
    }

    float TimelineView::TimeAt(UnityEngine::Vector2 local) const
    {
        if (!_root || !_data) return 0.0f;
        auto rect = _root->get_rect();
        float width = rect.get_xMax() - rect.get_xMin();
        float t = width > 0.0f ? std::clamp((local.x - rect.get_xMin()) / width, 0.0f, 1.0f) : 0.0f;
        return t * _data->Duration();
    }

    TimelineGrab TimelineView::GrabAt(UnityEngine::Vector2 local, ReplayLoop* loop) const
    {
        if (!loop || !loop->Active()) return TimelineGrab::Seek;

        float toStart = std::abs(local.x - XAt(loop->Start()));
        float toEnd = std::abs(local.x - XAt(loop->End()));
        if (std::min(toStart, toEnd) > _handleGrab)
        {
            return TimelineGrab::Seek;
        }
        return toStart <= toEnd ? TimelineGrab::LoopStart : TimelineGrab::LoopEnd;
    }

    HMUI::ImageView* TimelineView::Fill(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Color color, UnityEngine::Sprite* whitePixel)
    {
        auto* image = UIElements::CreateImage(parent, name, {0.0f, 0.0f}, {0.0f, 0.0f});
        image->set_sprite(whitePixel);
        image->set_color(color);
        auto rect = image->get_rectTransform();
        rect->set_anchorMin({0.0f, 0.0f});
        rect->set_anchorMax({1.0f, 1.0f});
        rect->set_sizeDelta({0.0f, 0.0f});
        return image;
    }

    UnityEngine::RectTransform* TimelineView::Handle(std::string_view name, float height, float line, UnityEngine::Sprite* whitePixel)
    {
        auto* handle = UIElements::CreateRect(_root.ptr(), name, {0.0f, 0.0f}, {line * 3.0f, height * 1.12f});
        auto* bar = Fill(handle, "Bar", LeaderboardStyle::Primary, whitePixel);
        bar->set_raycastTarget(false);
        return handle;
    }

    float TimelineView::Progress(float time) const
    {
        if (!_data || _data->Duration() <= 0.0f) return 0.0f;
        return std::clamp(time / _data->Duration(), 0.0f, 1.0f);
    }

    float TimelineView::XAt(float time) const
    {
        if (!_root) return 0.0f;
        auto rect = _root->get_rect();
        float p = Progress(time);
        return rect.get_xMin() + (rect.get_xMax() - rect.get_xMin()) * p;
    }

    TimelineScrub::TimelineScrub(
        TimelineView* view,
        Playback::ReplayTimeSyncController* timeSync,
        ReplayTimelineData* data,
        ReplayLoop* loop)
        : _view(view)
        , _timeSync(timeSync)
        , _data(data)
        , _loop(loop)
    {
    }

    void TimelineScrub::Press(UnityEngine::Vector2 local)
    {
        if (!_view) return;
        _grab = _view->GrabAt(local, _loop.ptr());
        Drag(local);
    }

    void TimelineScrub::Drag(UnityEngine::Vector2 local)
    {
        if (!_grab.has_value() || !_view || !_data) return;
        float time = std::min(_view->TimeAt(local), _data->Limit());
        switch (*_grab)
        {
            case TimelineGrab::LoopStart:
                if (_loop) _loop->SetStart(time);
                break;
            case TimelineGrab::LoopEnd:
                if (_loop) _loop->SetEnd(time);
                break;
            default:
                if (_timeSync) _timeSync->OverrideTime(time);
                break;
        }
    }

    void TimelineScrub::Release()
    {
        _grab.reset();
    }

    void TimelinePointer::ctor()
    {
        INVOKE_CTOR();
    }

    void TimelinePointer::Bind(std::unique_ptr<TimelineScrub> scrub, UnityEngine::RectTransform* rect)
    {
        _scrub = std::move(scrub);
        _rect = rect;
    }

    void TimelinePointer::OnPointerDown(UnityEngine::EventSystems::PointerEventData* eventData)
    {
        UnityEngine::Vector2 local{};
        if (_scrub && TryLocal(eventData, local))
        {
            _scrub->Press(local);
        }
    }

    void TimelinePointer::OnInitializePotentialDrag(UnityEngine::EventSystems::PointerEventData* eventData)
    {
        if (eventData) eventData->set_useDragThreshold(false);
    }

    void TimelinePointer::OnDrag(UnityEngine::EventSystems::PointerEventData* eventData)
    {
        UnityEngine::Vector2 local{};
        if (_scrub && TryLocal(eventData, local))
        {
            _scrub->Drag(local);
        }
    }

    void TimelinePointer::OnPointerUp(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_scrub) _scrub->Release();
    }

    void TimelinePointer::OnDisable()
    {
        if (_scrub) _scrub->Release();
    }

    bool TimelinePointer::TryLocal(UnityEngine::EventSystems::PointerEventData* eventData, UnityEngine::Vector2& local) const
    {
        if (!eventData || !_rect) return false;
        auto raycast = eventData->get_pointerCurrentRaycast();
        if (!raycast.get_isValid()) return false;
        UnityEngine::Vector3 pt = _rect->InverseTransformPoint(raycast.worldPosition);
        local = {pt.x, pt.y};
        return true;
    }
}
