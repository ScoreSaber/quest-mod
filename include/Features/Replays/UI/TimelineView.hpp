#pragma once

#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"
#include "Features/Replays/UI/ReplayLoop.hpp"
#include "Features/Replays/UI/ReplayTimelineData.hpp"
#include "Features/Replays/UI/ReplayUISprites.hpp"
#include "Utils/SafePtr.hpp"

#include <HMUI/ImageView.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IDragHandler.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IInitializePotentialDragHandler.hpp>
#include <UnityEngine/EventSystems/IPointerDownHandler.hpp>
#include <UnityEngine/EventSystems/IPointerUpHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Vector2.hpp>
#include <custom-types/shared/macros.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace ScoreSaber::ReplaySystem::UI
{
    enum class TimelineGrab
    {
        Seek,
        LoopStart,
        LoopEnd
    };

    class TimelineView
    {
      public:
        TimelineView(UnityEngine::RectTransform* host,
                     float height,
                     float line,
                     float radius,
                     ReplayTimelineData* data,
                     ReplayUISprites* sprites,
                     Core::Presentation::ScoreSaberUIMaterials* materials,
                     Core::Presentation::UIAnimator* animator);

        UnityEngine::RectTransform* Root() const { return _root.ptr(); }

        void SetTime(float time);
        void SetLoop(ReplayLoop* loop);
        float TimeAt(UnityEngine::Vector2 local) const;
        TimelineGrab GrabAt(UnityEngine::Vector2 local, ReplayLoop* loop) const;

      private:
        static HMUI::ImageView* Fill(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Color color, UnityEngine::Sprite* whitePixel);
        UnityEngine::RectTransform* Handle(std::string_view name, float height, float line, UnityEngine::Sprite* whitePixel);
        float Progress(float time) const;
        float XAt(float time) const;

        SafePtrUnity<UnityEngine::RectTransform> _root;
        SafePtrUnity<UnityEngine::RectTransform> _played;
        SafePtrUnity<UnityEngine::RectTransform> _playhead;
        SafePtrUnity<UnityEngine::RectTransform> _loopRegion;
        SafePtrUnity<UnityEngine::RectTransform> _loopStart;
        SafePtrUnity<UnityEngine::RectTransform> _loopEnd;
        SafePtr<ReplayTimelineData> _data;
        SafePtr<Core::Presentation::UIAnimator> _animator;
        float _handleGrab = 0.0f;
        bool _loopShown = false;
        float _shownProgress = std::numeric_limits<float>::quiet_NaN();
        std::optional<std::pair<float, float>> _shownLoop;
    };

    class TimelineScrub
    {
      public:
        TimelineScrub(TimelineView* view,
                      Playback::ReplayTimeSyncController* timeSync,
                      ReplayTimelineData* data,
                      ReplayLoop* loop);

        void Press(UnityEngine::Vector2 local);
        void Drag(UnityEngine::Vector2 local);
        void Release();

      private:
        TimelineView* _view = nullptr;
        SafePtr<Playback::ReplayTimeSyncController> _timeSync;
        SafePtr<ReplayTimelineData> _data;
        SafePtr<ReplayLoop> _loop;
        std::optional<TimelineGrab> _grab;
    };
}

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    TimelinePointer,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerDownHandler*,
    UnityEngine::EventSystems::IInitializePotentialDragHandler*,
    UnityEngine::EventSystems::IDragHandler*,
    UnityEngine::EventSystems::IPointerUpHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {

    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _rect);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerDown, &UnityEngine::EventSystems::IPointerDownHandler::OnPointerDown, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnInitializePotentialDrag, &UnityEngine::EventSystems::IInitializePotentialDragHandler::OnInitializePotentialDrag, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnDrag, &UnityEngine::EventSystems::IDragHandler::OnDrag, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerUp, &UnityEngine::EventSystems::IPointerUpHandler::OnPointerUp, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_CTOR(ctor);

  public:
    void Bind(std::unique_ptr<TimelineScrub> scrub, UnityEngine::RectTransform* rect);

  private:
    bool TryLocal(UnityEngine::EventSystems::PointerEventData* eventData, UnityEngine::Vector2& local) const;

    std::unique_ptr<TimelineScrub> _scrub;
};
