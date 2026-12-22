#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"
#include "Features/Replays/ReplayPlaybackContext.hpp"
#include "Features/Replays/UI/ReplayLoop.hpp"
#include "Features/Replays/UI/ReplayStatsReporter.hpp"
#include "Features/Replays/UI/ReplayTimelineData.hpp"
#include "Features/Replays/UI/ReplayUISprites.hpp"
#include "Features/Replays/UI/TimelineView.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ViewController.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Transform.hpp>
#include <UnityEngine/Vector2.hpp>
#include <bsml/shared/BSML/FloatingScreen/FloatingScreen.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <climits>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    ReplayHoverListener,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*)
{
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_CTOR(ctor);

  public:
    std::function<void(bool)> Hovered;
};

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::UI, ReplayHandPanel, HMUI::ViewController) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Playback::ReplayTimeSyncController*, _timeSync);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayTimelineData*, _timeline);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayLoop*, _loop);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayUISprites*, _sprites);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayStatsReporter*, _stats);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayPlaybackContext*, _replayContext);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);

    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<BSML::FloatingScreen>, _floatingScreen);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _timelineHost);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _titleText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _timeText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _beatText);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _moreButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _closeButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _exitButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _playButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _backButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _forwardButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _speedButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _viewButton);

    DECLARE_INJECT_METHOD(void, Construct,
                          Playback::ReplayTimeSyncController* timeSync,
                          ReplayTimelineData* timeline,
                          ReplayLoop* loop,
                          ReplayUISprites* sprites,
                          ReplayStatsReporter* stats,
                          Core::Presentation::ScoreSaberUIMaterials* materials,
                          ReplayPlaybackContext* replayContext,
                          Core::Presentation::UIAnimator* animator);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_INSTANCE_METHOD(void, Update);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);

    DECLARE_INSTANCE_METHOD(void, Close);
    DECLARE_INSTANCE_METHOD(void, Exit);
    DECLARE_INSTANCE_METHOD(void, TogglePlay);
    DECLARE_INSTANCE_METHOD(void, SeekBack);
    DECLARE_INSTANCE_METHOD(void, SeekForward);
    DECLARE_INSTANCE_METHOD(void, ToggleMore);
    DECLARE_INSTANCE_METHOD(void, ToggleSpeed);
    DECLARE_INSTANCE_METHOD(void, ToggleView);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<> CloseRequested;
    Utils::Event<> ExitRequested;
    Utils::Event<> SwapHandRequested;
    Utils::Event<const std::string&> ViewPreviewed;
    Utils::Event<const std::string&> ViewChosen;

    UnityEngine::Transform* ScreenTransform();
    bool Visible() const { return _visible; }
    void SetVisible(bool visible);

  private:
    enum class PopoverKind
    {
        None,
        More,
        Speed,
        View
    };

    class PopoverOption
    {
      public:
        PopoverOption(HMUI::ImageView* background, HMUI::CurvedTextMeshPro* label, HMUI::CurvedTextMeshPro* suffix);

        void SetSelected(bool selected);
        void SetHovered(bool hovered);
        void SetSuffix(const std::string& text, UnityEngine::Color color);

      private:
        void Apply();

        SafePtrUnity<HMUI::ImageView> _background;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _label;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _suffix;
        bool _selected = false;
        bool _hovered = false;
    };

    void TogglePopover(PopoverKind kind);
    void ClosePopovers();
    void ResetButtonHighlights();
    void ConfigureDropdownButton(Core::Presentation::BSML::ScoreSaberButton* button);
    void UpdateTriggerHighlights();
    void UpdateLoopVisuals(bool active);
    void UpdateSpeedVisuals(float speed);
    void UpdateViewButtonLabel();
    void UpdateViewOptions();
    void UpdateStatsReadout();

    void BuildPopovers(UnityEngine::RectTransform* root);
    void BuildMorePopover(UnityEngine::RectTransform* root);
    void BuildSpeedPopover(UnityEngine::RectTransform* root);
    void BuildViewPopover(UnityEngine::RectTransform* root);
    UnityEngine::RectTransform* CreatePopoverCard(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size);
    std::shared_ptr<PopoverOption> CreatePopoverOption(
        UnityEngine::RectTransform* parent,
        float width,
        float y,
        const std::string& label,
        std::function<void()> onClick,
        const std::string* suffix = nullptr,
        std::function<void(bool)> onHover = nullptr);
    std::shared_ptr<PopoverOption> CreateSpeedGridOption(UnityEngine::RectTransform* parent, float x, float y, float width, const std::string& label, float ratio);
    void CreateStepperButton(UnityEngine::RectTransform* parent, UnityEngine::Vector2 position, UnityEngine::Vector2 size, const std::string& label, const std::string& tooltip, std::function<void()> onClick);
    void BuildTooltip(UnityEngine::RectTransform* root);
    void AttachTooltip(Core::Presentation::BSML::ScoreSaberButton* button, std::function<std::string()> provider);
    void ShowTooltip(UnityEngine::RectTransform* target, std::function<std::string()> provider);
    void RefreshTooltipText();
    void HideTooltip(UnityEngine::RectTransform* target = nullptr);

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::unique_ptr<TimelineView> _timelineView;
    std::vector<std::string> _viewNames;
    std::string _selectedView;
    PopoverKind _openPopover = PopoverKind::None;

    SafePtrUnity<UnityEngine::GameObject> _popoverBackdrop;
    SafePtrUnity<UnityEngine::RectTransform> _morePopover;
    SafePtrUnity<UnityEngine::RectTransform> _speedPopover;
    SafePtrUnity<UnityEngine::RectTransform> _viewPopover;
    SafePtrUnity<UnityEngine::RectTransform> _tooltip;
    SafePtrUnity<HMUI::ImageView> _tooltipFill;
    SafePtrUnity<HMUI::ImageView> _tooltipBorder;
    SafePtrUnity<HMUI::CurvedTextMeshPro> _tooltipText;
    SafePtrUnity<UnityEngine::RectTransform> _tooltipTarget;
    std::function<std::string()> _tooltipProvider;
    std::shared_ptr<PopoverOption> _loopOption;
    SafePtrUnity<HMUI::CurvedTextMeshPro> _fpsText;
    SafePtrUnity<HMUI::CurvedTextMeshPro> _leftSpeedText;
    SafePtrUnity<HMUI::CurvedTextMeshPro> _rightSpeedText;
    SafePtrUnity<HMUI::CurvedTextMeshPro> _stepperSpeedText;
    std::vector<std::pair<float, std::shared_ptr<PopoverOption>>> _speedOptions;
    std::vector<std::pair<std::string, std::shared_ptr<PopoverOption>>> _viewOptions;
    std::vector<SafePtrUnity<Core::Presentation::BSML::ScoreSaberButton>> _buttons;

    int _shownSecond = -1;
    int _shownBeat = INT_MIN;
    bool _shownLoop = false;
    float _shownSpeed = std::numeric_limits<float>::quiet_NaN();
    int _shownFps = -1;
    float _shownLeft = std::numeric_limits<float>::quiet_NaN();
    float _shownRight = std::numeric_limits<float>::quiet_NaN();
    bool _visible = false;
};
