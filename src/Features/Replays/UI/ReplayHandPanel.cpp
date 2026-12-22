#include "Utils/SafePtr.hpp"
#include "Features/Replays/UI/ReplayHandPanel.hpp"

#include "Data/Private/Settings.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <GlobalNamespace/BeatmapLevel.hpp>
#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/CanvasGroup.hpp>
#include <UnityEngine/EventSystems/EventSystem.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/RectOffset.hpp>
#include <UnityEngine/Vector3.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <array>
#include <cmath>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayHoverListener);
DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayHandPanel);

namespace ScoreSaber::ReplaySystem::UI
{
    void ReplayHoverListener::ctor()
    {
        INVOKE_CTOR();
    }

    void ReplayHoverListener::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        if (Hovered) Hovered(true);
    }

    void ReplayHoverListener::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        if (Hovered) Hovered(false);
    }

    void ReplayHoverListener::OnDisable()
    {
        if (Hovered) Hovered(false);
    }

    using namespace Features::Leaderboards::UI;

    namespace
    {
        constexpr float PanelWidth = 64.0f;
        constexpr float PanelHeight = 28.0f;
        constexpr float Radius = 1.0f;
        constexpr float PopoverRadius = 1.1f;
        constexpr float PopoverItemHeight = 3.15f;
        constexpr float PopoverItemGap = 0.4f;
        constexpr float PopoverPad = 0.7f;

        constexpr std::array<float, 3> SlowSpeedPresets = {0.1f, 0.5f, 0.75f};
        constexpr std::array<float, 3> FastSpeedPresets = {1.25f, 1.5f, 2.0f};
        const UnityEngine::Color PopoverFill{0.095f, 0.095f, 0.11f, 0.98f};
        const UnityEngine::Color PopoverItemHover{1.0f, 1.0f, 1.0f, 0.10f};
        const UnityEngine::Color PopoverItemSelected{1.0f, 0.824f, 0.039f, 0.16f};

        std::string FormatSpeedMultiplier(float ratio)
        {
            std::string formatted = fmt::format("{:.2f}", ratio);
            while (formatted.size() > 1 && formatted.back() == '0')
            {
                formatted.pop_back();
            }
            if (!formatted.empty() && formatted.back() == '.')
            {
                formatted.pop_back();
            }
            formatted += "\xC3\x97";
            return formatted;
        }
    }

    ReplayHandPanel::PopoverOption::PopoverOption(HMUI::ImageView* background, HMUI::CurvedTextMeshPro* label, HMUI::CurvedTextMeshPro* suffix)
        : _background(background)
        , _label(label)
        , _suffix(suffix)
    {
    }

    void ReplayHandPanel::PopoverOption::SetSelected(bool selected)
    {
        _selected = selected;
        Apply();
    }

    void ReplayHandPanel::PopoverOption::SetHovered(bool hovered)
    {
        _hovered = hovered;
        Apply();
    }

    void ReplayHandPanel::PopoverOption::SetSuffix(const std::string& text, UnityEngine::Color color)
    {
        if (_suffix)
        {
            _suffix->set_text(StringW(text));
            _suffix->set_color(color);
        }
    }

    void ReplayHandPanel::PopoverOption::Apply()
    {
        if (_background)
        {
            _background->set_color(_hovered
                ? PopoverItemHover
                : (_selected ? PopoverItemSelected : UnityEngine::Color::get_clear()));
        }
        if (_label)
        {
            _label->set_color(_selected ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);
        }
    }

    void ReplayHandPanel::ctor()
    {
        INVOKE_CTOR();
    }

    void ReplayHandPanel::Construct(
        Playback::ReplayTimeSyncController* timeSync,
        ReplayTimelineData* timeline,
        ReplayLoop* loop,
        ReplayUISprites* sprites,
        ReplayStatsReporter* stats,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        ReplayPlaybackContext* replayContext,
        Core::Presentation::UIAnimator* animator)
    {
        _timeSync = timeSync;
        _timeline = timeline;
        _loop = loop;
        _sprites = sprites;
        _stats = stats;
        _materials = materials;
        _replayContext = replayContext;
        _animator = animator;

        _viewNames.clear();
        for (const auto& pos : Data::Private::Settings::spectatorPositions)
        {
            _viewNames.push_back(pos.name);
        }
        _selectedView = _viewNames.empty() ? "Main" : _viewNames.front();

        _floatingScreen = BSML::FloatingScreen::CreateFloatingScreen(
            {PanelWidth, PanelHeight},
            false,
            UnityEngine::Vector3::get_zero(),
            UnityEngine::Quaternion::get_identity(),
            0.0f,
            false);
        if (auto* canvas = _floatingScreen->GetComponent<UnityEngine::Canvas*>())
        {
            canvas->set_sortingOrder(31);
        }
        _floatingScreen->set_name("ScoreSaber Replay Panel");
        auto scale = _floatingScreen->get_transform()->get_localScale();
        _floatingScreen->get_transform()->set_localScale({scale.x * 0.5f, scale.y * 0.5f, scale.z * 0.5f});
        _floatingScreen->get_gameObject()->SetActive(false);
        set_name("ScoreSaber Replay Panel View");
    }

    UnityEngine::Transform* ReplayHandPanel::ScreenTransform()
    {
        return _floatingScreen ? _floatingScreen->get_transform().ptr() : nullptr;
    }

    void ReplayHandPanel::SetVisible(bool visible)
    {
        if (_visible == visible) return;
        _visible = visible;
        if (!visible)
        {
            ClosePopovers();
            HideTooltip();
            ResetButtonHighlights();
            if (auto eventSystem = UnityEngine::EventSystems::EventSystem::get_current())
            {
                eventSystem->SetSelectedGameObject(nullptr);
            }
        }
        else
        {
            ResetButtonHighlights();
            if (_floatingScreen && !_floatingScreen->get_gameObject()->get_activeSelf())
            {
                _floatingScreen->get_gameObject()->SetActive(true);
            }
        }

        if (auto cg = get_canvasGroup())
        {
            cg->set_blocksRaycasts(visible);
        }
        if (_floatingScreen)
        {
            _floatingScreen->SetRootViewController(
                visible ? static_cast<HMUI::ViewController*>(this) : nullptr,
                visible ? HMUI::ViewController::AnimationType::In : HMUI::ViewController::AnimationType::Out);
        }
    }

    void ReplayHandPanel::DidActivate(bool firstActivation, bool, bool)
    {
        if (firstActivation)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::ReplayHandPanel_bsml, get_transform(), this);

            if (_playButton && _playButton->Background && _playButton->Icon)
            {
                if (_materials) _materials->ConfigureRoundedRect(_playButton->Background, Radius);
                _playButton->Background->set_defaultColor(LeaderboardStyle::Primary);
                _playButton->Background->set_highlightColor(LeaderboardStyle::PrimaryHover);
                _playButton->Icon->set_color(LeaderboardStyle::Background);
            }

            ConfigureDropdownButton(_speedButton);
            ConfigureDropdownButton(_viewButton);
            UpdateViewButtonLabel();

            if (_timelineHost)
            {
                _timelineView = std::make_unique<TimelineView>(_timelineHost, 10.4f, 0.14f, Radius, _timeline, _sprites, _materials, _animator);
                auto* pointer = _timelineView->Root()->get_gameObject()->AddComponent<TimelinePointer*>();
                pointer->Bind(std::make_unique<TimelineScrub>(_timelineView.get(), _timeSync, _timeline, _loop), _timelineView->Root());
            }

            if (_titleText && _replayContext)
            {
                std::string playerName = Paper::StringConvert::from_utf16(_replayContext->GetPlayerName());
                std::string songName;
                if (auto* level = _replayContext->GetBeatmapLevel(); level && level->songName)
                {
                    songName = static_cast<std::string>(level->songName);
                }
                _titleText->set_text(StringW(fmt::format("<b>{}</b>  <color={}>{}</color>", playerName, LeaderboardStyle::MutedHex, songName)));
            }

            _buttons.clear();
            auto buttons = GetComponentsInChildren<Core::Presentation::BSML::ScoreSaberButton*>(true);
            if (buttons)
            {
                for (auto* button : buttons)
                {
                    if (button) _buttons.emplace_back(button);
                }
            }

            auto root = get_rectTransform();
            BuildPopovers(root.ptr());
            BuildTooltip(root.ptr());
            SafePtrUnity<ReplayHandPanel> self(this);
            AttachTooltip(_moreButton, []() { return std::string("More controls"); });
            AttachTooltip(_closeButton, []() { return std::string("Hide panel (double-click trigger)"); });
            AttachTooltip(_exitButton, []() { return std::string("Exit replay"); });
            AttachTooltip(_playButton, [self]() { return (self && self->_timeSync && self->_timeSync->IsPlaying()) ? std::string("Pause") : std::string("Play"); });
            AttachTooltip(_backButton, []() { return std::string("Back 5 seconds"); });
            AttachTooltip(_forwardButton, []() { return std::string("Forward 5 seconds"); });
            AttachTooltip(_speedButton, []() { return std::string("Playback speed"); });
            AttachTooltip(_viewButton, []() { return std::string("Camera view"); });
            ClosePopovers();
        }

        ResetButtonHighlights();
    }

    void ReplayHandPanel::ResetButtonHighlights()
    {
        for (auto& button : _buttons)
        {
            if (button) button->ResetHighlight();
        }
    }

    void ReplayHandPanel::Update()
    {
        if (!_timelineView || !_visible || !_timeSync || !_timeline) return;

        float time = _timeSync->SongTime();
        _timelineView->SetTime(time);
        _timelineView->SetLoop(_loop);

        int second = static_cast<int>(time);
        if (second != _shownSecond)
        {
            _shownSecond = second;
            if (_timeText)
            {
                _timeText->set_text(StringW(fmt::format("{} <color={}>/ {}</color>",
                    ReplayTimelineData::Clock(time), LeaderboardStyle::MutedHex, ReplayTimelineData::Clock(_timeline->Duration()))));
            }
        }

        int beat = _timeline->Beat(time);
        bool loopActive = _loop && _loop->Active();
        if (beat != _shownBeat || loopActive != _shownLoop)
        {
            _shownBeat = beat;
            _shownLoop = loopActive;
            if (_beatText)
            {
                if (loopActive)
                {
                    _beatText->set_text(StringW(fmt::format("{}  <color={}>Loop</color>",
                        ReplayTimelineData::BeatLabel(beat), LeaderboardStyle::ToHtmlRgb(LeaderboardStyle::Primary))));
                }
                else
                {
                    _beatText->set_text(StringW(ReplayTimelineData::BeatLabel(beat)));
                }
            }
            UpdateLoopVisuals(loopActive);
        }

        float speed = _timeSync->SpeedRatio();
        if (speed != _shownSpeed)
        {
            _shownSpeed = speed;
            UpdateSpeedVisuals(speed);
        }

        if (_playButton && _playButton->Icon && _sprites)
        {
            auto* sprite = _timeSync->IsPlaying() ? _sprites->Pause() : _sprites->Play();
            if (_playButton->Icon->get_sprite().ptr() != sprite)
            {
                _playButton->Icon->set_sprite(sprite);
                if (_animator) _animator->Pop(_playButton->Icon->get_transform().ptr(), 0.7f);
                RefreshTooltipText();
            }
        }

        if (_openPopover == PopoverKind::More)
        {
            UpdateStatsReadout();
        }
    }

    void ReplayHandPanel::Close() { CloseRequested.Invoke(); }
    void ReplayHandPanel::Exit() { ExitRequested.Invoke(); }
    void ReplayHandPanel::TogglePlay() { if (_timeSync) _timeSync->TogglePause(); }
    void ReplayHandPanel::SeekBack() { if (_timeSync) _timeSync->SeekBy(-Playback::ReplayTimeSyncController::SeekSeconds); }
    void ReplayHandPanel::SeekForward() { if (_timeSync) _timeSync->SeekBy(Playback::ReplayTimeSyncController::SeekSeconds); }
    void ReplayHandPanel::ToggleMore() { TogglePopover(PopoverKind::More); }
    void ReplayHandPanel::ToggleSpeed() { TogglePopover(PopoverKind::Speed); }
    void ReplayHandPanel::ToggleView() { TogglePopover(PopoverKind::View); }

    void ReplayHandPanel::TogglePopover(PopoverKind kind)
    {
        if (_openPopover == kind || kind == PopoverKind::None)
        {
            ClosePopovers();
            return;
        }

        ClosePopovers();
        _openPopover = kind;
        if (_popoverBackdrop)
        {
            _popoverBackdrop->SetActive(true);
            _popoverBackdrop->get_transform()->SetAsLastSibling();
        }

        UnityEngine::RectTransform* popover = nullptr;
        switch (kind)
        {
            case PopoverKind::More: popover = _morePopover.ptr(); break;
            case PopoverKind::Speed: popover = _speedPopover.ptr(); break;
            case PopoverKind::View: popover = _viewPopover.ptr(); break;
            default: break;
        }
        if (!popover) return;

        popover->get_gameObject()->SetActive(true);
        popover->SetAsLastSibling();

        if (kind == PopoverKind::More)
        {
            UpdateLoopVisuals(_loop && _loop->Active());
            UpdateStatsReadout();
        }
        else if (kind == PopoverKind::Speed && _timeSync)
        {
            UpdateSpeedVisuals(_timeSync->SpeedRatio());
        }
        else if (kind == PopoverKind::View)
        {
            UpdateViewOptions();
        }

        UpdateTriggerHighlights();
    }

    void ReplayHandPanel::ClosePopovers()
    {
        _openPopover = PopoverKind::None;
        HideTooltip();
        if (_popoverBackdrop) _popoverBackdrop->SetActive(false);
        if (_morePopover) _morePopover->get_gameObject()->SetActive(false);
        if (_speedPopover) _speedPopover->get_gameObject()->SetActive(false);
        if (_viewPopover) _viewPopover->get_gameObject()->SetActive(false);
        UpdateTriggerHighlights();
    }

    void ReplayHandPanel::ConfigureDropdownButton(Core::Presentation::BSML::ScoreSaberButton* button)
    {
        if (!button) return;
        if (button->Content)
        {
            button->Content->set_padding(UnityEngine::RectOffset::New_ctor(2, 2, 0, 0));
            button->Content->set_spacing(0.6f);
        }
        if (button->Icon)
        {
            button->Icon->set_color(LeaderboardStyle::Muted);
            button->Icon->get_transform()->SetAsLastSibling();
        }
        if (button->Label)
        {
            button->Label->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        }
    }

    void ReplayHandPanel::UpdateTriggerHighlights()
    {
        if (!_moreButton) return;

        bool moreHighlighted = _openPopover == PopoverKind::More || (_loop && _loop->Active());
        if (_moreButton->Background) _moreButton->Background->set_defaultColor(moreHighlighted ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        if (_moreButton->Label) _moreButton->Label->set_color(moreHighlighted ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);

        if (_speedButton && _speedButton->Background)
        {
            _speedButton->Background->set_defaultColor(_openPopover == PopoverKind::Speed ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        }
        if (_viewButton && _viewButton->Background)
        {
            _viewButton->Background->set_defaultColor(_openPopover == PopoverKind::View ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        }
    }

    void ReplayHandPanel::UpdateLoopVisuals(bool active)
    {
        if (_loopOption)
        {
            _loopOption->SetSelected(active);
            _loopOption->SetSuffix(active ? "On" : "Off", active ? LeaderboardStyle::Primary : LeaderboardStyle::Muted);
        }
        UpdateTriggerHighlights();
    }

    void ReplayHandPanel::UpdateSpeedVisuals(float speed)
    {
        if (_speedButton)
        {
            _speedButton->ApplyText(FormatSpeedMultiplier(speed));
        }
        if (_stepperSpeedText)
        {
            _stepperSpeedText->set_text(StringW(fmt::format("{}%", static_cast<int>(std::round(speed * 100.0f)))));
        }
        for (const auto& [ratio, option] : _speedOptions)
        {
            if (option) option->SetSelected(std::abs(speed - ratio) < 0.025f);
        }
    }

    void ReplayHandPanel::UpdateViewButtonLabel()
    {
        if (!_viewButton) return;
        std::string label = _selectedView.empty() ? "Main" : _selectedView;
        if (label.size() > 7)
        {
            label = label.substr(0, 6);
            while (!label.empty() && label.back() == ' ')
            {
                label.pop_back();
            }
            label += "\xE2\x80\xA6";
        }
        _viewButton->ApplyText(label);
    }

    void ReplayHandPanel::UpdateViewOptions()
    {
        for (const auto& [name, option] : _viewOptions)
        {
            if (option) option->SetSelected(name == _selectedView);
        }
    }

    void ReplayHandPanel::UpdateStatsReadout()
    {
        if (!_fpsText || !_stats) return;

        if (_stats->Fps() != _shownFps)
        {
            _shownFps = _stats->Fps();
            _fpsText->set_text(StringW(fmt::format("<color={}>FPS</color> {}", LeaderboardStyle::MutedHex, _shownFps)));
            _fpsText->set_color(_stats->FpsColor());
        }
        if (_stats->LeftSaberSpeed() != _shownLeft)
        {
            _shownLeft = _stats->LeftSaberSpeed();
            if (_leftSpeedText)
            {
                _leftSpeedText->set_text(StringW(fmt::format("<color={}>L</color> {:.1f}", LeaderboardStyle::MutedHex, _shownLeft)));
                _leftSpeedText->set_color(LeaderboardStyle::LeftHand);
            }
        }
        if (_stats->RightSaberSpeed() != _shownRight)
        {
            _shownRight = _stats->RightSaberSpeed();
            if (_rightSpeedText)
            {
                _rightSpeedText->set_text(StringW(fmt::format("<color={}>R</color> {:.1f}", LeaderboardStyle::MutedHex, _shownRight)));
                _rightSpeedText->set_color(LeaderboardStyle::RightHand);
            }
        }
    }

    void ReplayHandPanel::BuildPopovers(UnityEngine::RectTransform* root)
    {
        if (!root) return;

        auto* backdropImage = UIElements::CreateImage(root, "PopoverBackdrop", {0.0f, 0.0f}, {0.0f, 0.0f});
        UIElements::Stretch(backdropImage->get_rectTransform());
        backdropImage->set_color(UnityEngine::Color::get_clear());
        backdropImage->set_raycastTarget(true);
        _popoverBackdrop = backdropImage->get_gameObject();

        SafePtrUnity<ReplayHandPanel> self(this);
        auto* backdropTarget = _popoverBackdrop->AddComponent<PointerTarget*>();
        backdropTarget->Clicked = [self]() {
            if (self) self->ClosePopovers();
        };

        BuildMorePopover(root);
        BuildSpeedPopover(root);
        BuildViewPopover(root);
    }

    void ReplayHandPanel::BuildMorePopover(UnityEngine::RectTransform* root)
    {
        constexpr float width = 27.0f;
        constexpr float statsHeight = 3.2f;
        float height = PopoverPad * 2.0f + PopoverItemHeight * 3.0f + PopoverItemGap * 3.0f + 0.3f + statsHeight;
        _morePopover = CreatePopoverCard(root, "MorePopover", {16.2f, 7.6f - height * 0.5f}, {width, height});

        float itemWidth = width - PopoverPad * 2.0f;
        float y = height * 0.5f - PopoverPad - PopoverItemHeight * 0.5f;

        SafePtrUnity<ReplayHandPanel> self(this);
        std::string offSuffix = "Off";
        _loopOption = CreatePopoverOption(_morePopover.ptr(), itemWidth, y, "Loop section", [self]() {
            if (self && self->_loop) self->_loop->Toggle();
        }, &offSuffix);
        y -= PopoverItemHeight + PopoverItemGap;

        CreatePopoverOption(_morePopover.ptr(), itemWidth, y, "Restart song", [self]() {
            if (!self) return;
            if (self->_timeSync) self->_timeSync->OverrideTime(0.0f);
            self->ClosePopovers();
        });
        y -= PopoverItemHeight + PopoverItemGap;

        CreatePopoverOption(_morePopover.ptr(), itemWidth, y, "Switch hand", [self]() {
            if (!self) return;
            self->ClosePopovers();
            self->SwapHandRequested.Invoke();
        });
        y -= PopoverItemHeight * 0.5f + PopoverItemGap * 0.6f;

        auto* sep = UIElements::CreateImage(_morePopover.ptr(), "Sep", {0.0f, y}, {itemWidth, 0.2f});
        sep->set_color(LeaderboardStyle::Separator);
        y -= 0.2f + PopoverItemGap * 0.6f + statsHeight * 0.5f;

        float colWidth = itemWidth / 3.0f;
        _fpsText = UIElements::CreateText(_morePopover.ptr(), "Fps", {-colWidth, y}, {colWidth, statsHeight}, 2.4f, TMPro::TextAlignmentOptions::Capline);
        _fpsText->set_fontStyle(TMPro::FontStyles::Bold);
        _leftSpeedText = UIElements::CreateText(_morePopover.ptr(), "Left", {0.0f, y}, {colWidth, statsHeight}, 2.4f, TMPro::TextAlignmentOptions::Capline);
        _leftSpeedText->set_fontStyle(TMPro::FontStyles::Bold);
        _rightSpeedText = UIElements::CreateText(_morePopover.ptr(), "Right", {colWidth, y}, {colWidth, statsHeight}, 2.4f, TMPro::TextAlignmentOptions::Capline);
        _rightSpeedText->set_fontStyle(TMPro::FontStyles::Bold);
    }

    void ReplayHandPanel::BuildSpeedPopover(UnityEngine::RectTransform* root)
    {
        constexpr float width = 25.0f;
        constexpr float stepperHeight = 3.3f;
        float height = PopoverPad * 2.0f + PopoverItemHeight * 3.0f + PopoverItemGap * 3.0f + 0.3f + stepperHeight;
        _speedPopover = CreatePopoverCard(root, "SpeedPopover", {10.8f, 2.0f - height * 0.5f}, {width, height});

        float itemWidth = width - PopoverPad * 2.0f;
        float colWidth = (itemWidth - PopoverItemGap * 2.0f) / 3.0f;
        float y = height * 0.5f - PopoverPad - PopoverItemHeight * 0.5f;
        _speedOptions.clear();

        for (int i = 0; i < static_cast<int>(SlowSpeedPresets.size()); ++i)
        {
            float ratio = SlowSpeedPresets[i];
            float x = (i - 1) * (colWidth + PopoverItemGap);
            auto option = CreateSpeedGridOption(_speedPopover.ptr(), x, y, colWidth, FormatSpeedMultiplier(ratio), ratio);
            _speedOptions.emplace_back(ratio, std::move(option));
        }

        SafePtrUnity<ReplayHandPanel> self(this);
        y -= PopoverItemHeight + PopoverItemGap;
        std::string defaultSuffix = "Default";
        auto defaultOption = CreatePopoverOption(_speedPopover.ptr(), itemWidth, y, "1\xC3\x97", [self]() {
            if (!self) return;
            if (self->_timeSync) self->_timeSync->SetSpeed(1.0f);
            self->ClosePopovers();
        }, &defaultSuffix);
        _speedOptions.emplace_back(1.0f, std::move(defaultOption));

        y -= PopoverItemHeight + PopoverItemGap;
        for (int i = 0; i < static_cast<int>(FastSpeedPresets.size()); ++i)
        {
            float ratio = FastSpeedPresets[i];
            float x = (i - 1) * (colWidth + PopoverItemGap);
            auto option = CreateSpeedGridOption(_speedPopover.ptr(), x, y, colWidth, FormatSpeedMultiplier(ratio), ratio);
            _speedOptions.emplace_back(ratio, std::move(option));
        }

        y -= PopoverItemHeight * 0.5f + PopoverItemGap * 0.6f;
        auto* sep = UIElements::CreateImage(_speedPopover.ptr(), "Sep", {0.0f, y}, {itemWidth, 0.2f});
        sep->set_color(LeaderboardStyle::Separator);
        y -= 0.2f + PopoverItemGap * 0.6f + stepperHeight * 0.5f;

        CreateStepperButton(_speedPopover.ptr(), {-itemWidth * 0.5f + 2.4f, y}, {4.8f, stepperHeight}, "\xE2\x88\x92", "Decrease speed", [self]() {
            if (self && self->_timeSync) self->_timeSync->StepSpeed(-Playback::ReplayTimeSyncController::SpeedStep);
        });

        auto* resetHit = UIElements::CreateImage(_speedPopover.ptr(), "ResetSpeed", {0.0f, y}, {itemWidth - 10.2f, stepperHeight});
        resetHit->set_color(UnityEngine::Color::get_clear());
        resetHit->set_raycastTarget(true);
        _stepperSpeedText = UIElements::CreateText(resetHit->get_rectTransform(), "Label", {0.0f, 0.0f}, {itemWidth - 10.2f, stepperHeight}, 2.45f, TMPro::TextAlignmentOptions::Capline);
        _stepperSpeedText->set_fontStyle(TMPro::FontStyles::Bold);
        _stepperSpeedText->set_color(LeaderboardStyle::Foreground);

        SafePtrUnity<UnityEngine::RectTransform> resetRect(resetHit->get_rectTransform());
        auto* resetTarget = resetHit->get_gameObject()->AddComponent<PointerTarget*>();
        resetTarget->Clicked = [self]() {
            UIElements::PlayClickSound();
            if (self && self->_timeSync) self->_timeSync->ResetSpeed();
        };
        resetTarget->Hovered = [self, resetRect](bool hovered) {
            if (!self) return;
            if (self->_stepperSpeedText)
            {
                self->_stepperSpeedText->set_color(hovered ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);
            }
            if (hovered)
            {
                if (resetRect) self->ShowTooltip(resetRect.ptr(), []() { return std::string("Reset to 100%"); });
            }
            else
            {
                self->HideTooltip(resetRect ? resetRect.ptr() : nullptr);
            }
        };

        CreateStepperButton(_speedPopover.ptr(), {itemWidth * 0.5f - 2.4f, y}, {4.8f, stepperHeight}, "+", "Increase speed", [self]() {
            if (self && self->_timeSync) self->_timeSync->StepSpeed(Playback::ReplayTimeSyncController::SpeedStep);
        });
    }

    std::shared_ptr<ReplayHandPanel::PopoverOption> ReplayHandPanel::CreateSpeedGridOption(
        UnityEngine::RectTransform* parent,
        float x,
        float y,
        float width,
        const std::string& label,
        float ratio)
    {
        auto* bg = UIElements::CreateImage(parent, "SpeedOption", {x, y}, {width, PopoverItemHeight});
        if (_materials) _materials->ConfigureRoundedRect(bg, 0.7f);
        bg->set_color(UnityEngine::Color::get_clear());
        bg->set_raycastTarget(true);

        auto* text = UIElements::CreateText(bg->get_rectTransform(), "Label", {0.0f, 0.0f}, {width, PopoverItemHeight}, 2.45f, TMPro::TextAlignmentOptions::Capline);
        text->set_fontStyle(TMPro::FontStyles::Bold);
        text->set_text(StringW(label));
        text->set_color(LeaderboardStyle::Foreground);

        auto option = std::make_shared<PopoverOption>(bg, text, nullptr);
        SafePtrUnity<ReplayHandPanel> self(this);
        auto* target = bg->get_gameObject()->AddComponent<PointerTarget*>();
        target->Clicked = [self, ratio]() {
            UIElements::PlayClickSound();
            if (!self) return;
            if (self->_timeSync) self->_timeSync->SetSpeed(ratio);
            self->ClosePopovers();
        };
        target->Hovered = [option](bool hovered) {
            option->SetHovered(hovered);
        };
        return option;
    }

    void ReplayHandPanel::BuildViewPopover(UnityEngine::RectTransform* root)
    {
        constexpr float width = 20.0f;
        int count = std::max(1, static_cast<int>(_viewNames.size()));
        float height = PopoverPad * 2.0f + count * PopoverItemHeight + std::max(0, count - 1) * PopoverItemGap;
        _viewPopover = CreatePopoverCard(root, "ViewPopover", {19.6f, 2.0f - height * 0.5f}, {width, height});

        float itemWidth = width - PopoverPad * 2.0f;
        float y = height * 0.5f - PopoverPad - PopoverItemHeight * 0.5f;
        _viewOptions.clear();

        SafePtrUnity<ReplayHandPanel> self(this);
        for (const auto& viewName : _viewNames)
        {
            auto option = CreatePopoverOption(
                _viewPopover.ptr(),
                itemWidth,
                y,
                viewName,
                [self, viewName]() {
                    if (!self) return;
                    self->_selectedView = viewName;
                    self->UpdateViewButtonLabel();
                    self->ClosePopovers();
                    self->ViewChosen.Invoke(viewName);
                },
                nullptr,
                [self, viewName](bool hovered) {
                    if (hovered && self)
                    {
                        self->ViewPreviewed.Invoke(viewName);
                    }
                });
            _viewOptions.emplace_back(viewName, std::move(option));
            y -= PopoverItemHeight + PopoverItemGap;
        }
    }

    UnityEngine::RectTransform* ReplayHandPanel::CreatePopoverCard(
        UnityEngine::RectTransform* parent,
        std::string_view name,
        UnityEngine::Vector2 position,
        UnityEngine::Vector2 size)
    {
        auto* card = UIElements::CreateRect(parent, name, position, size);
        auto* fill = UIElements::CreateImage(card, "Fill", {0.0f, 0.0f}, size);
        if (_materials) _materials->ConfigureRoundedRect(fill, PopoverRadius);
        fill->set_color(PopoverFill);
        fill->set_raycastTarget(true);

        auto* border = UIElements::CreateImage(card, "Border", {0.0f, 0.0f}, size);
        if (_materials) _materials->ConfigureOutlinedRect(border, PopoverRadius);
        border->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.45f));
        return card;
    }

    std::shared_ptr<ReplayHandPanel::PopoverOption> ReplayHandPanel::CreatePopoverOption(
        UnityEngine::RectTransform* parent,
        float width,
        float y,
        const std::string& label,
        std::function<void()> onClick,
        const std::string* suffix,
        std::function<void(bool)> onHover)
    {
        auto* bg = UIElements::CreateImage(parent, "Option", {0.0f, y}, {width, PopoverItemHeight});
        if (_materials) _materials->ConfigureRoundedRect(bg, 0.7f);
        bg->set_color(UnityEngine::Color::get_clear());
        bg->set_raycastTarget(true);

        auto* text = UIElements::CreateText(bg->get_rectTransform(), "Label", {1.1f, 0.0f}, {width - 2.2f, PopoverItemHeight}, 2.5f, TMPro::TextAlignmentOptions::CaplineLeft);
        text->set_fontStyle(TMPro::FontStyles::Bold);
        text->set_text(StringW(label));
        text->set_color(LeaderboardStyle::Foreground);

        HMUI::CurvedTextMeshPro* suffixText = nullptr;
        if (suffix)
        {
            suffixText = UIElements::CreateText(bg->get_rectTransform(), "Suffix", {-1.1f, 0.0f}, {width - 2.2f, PopoverItemHeight}, 2.3f, TMPro::TextAlignmentOptions::CaplineRight);
            suffixText->set_text(StringW(*suffix));
            suffixText->set_color(LeaderboardStyle::Muted);
        }

        auto option = std::make_shared<PopoverOption>(bg, text, suffixText);
        auto* target = bg->get_gameObject()->AddComponent<PointerTarget*>();
        target->Clicked = [onClick = std::move(onClick)]() {
            UIElements::PlayClickSound();
            if (onClick) onClick();
        };
        target->Hovered = [option, onHover = std::move(onHover)](bool hovered) {
            option->SetHovered(hovered);
            if (onHover) onHover(hovered);
        };
        return option;
    }

    void ReplayHandPanel::CreateStepperButton(
        UnityEngine::RectTransform* parent,
        UnityEngine::Vector2 position,
        UnityEngine::Vector2 size,
        const std::string& label,
        const std::string& tooltip,
        std::function<void()> onClick)
    {
        auto* bg = UIElements::CreateImage(parent, "Stepper", position, size);
        if (_materials) _materials->ConfigureOutlinedRect(bg, 0.7f);
        bg->set_color(LeaderboardStyle::Control);
        bg->set_raycastTarget(true);

        auto* text = UIElements::CreateText(bg->get_rectTransform(), "Label", {0.0f, 0.0f}, size, 2.8f, TMPro::TextAlignmentOptions::Midline);
        text->set_fontStyle(TMPro::FontStyles::Bold);
        text->set_color(LeaderboardStyle::Foreground);
        text->set_text(StringW(label));

        SafePtrUnity<ReplayHandPanel> self(this);
        SafePtrUnity<HMUI::ImageView> bgSafe(bg);
        SafePtrUnity<UnityEngine::RectTransform> bgRect(bg->get_rectTransform());
        auto* target = bg->get_gameObject()->AddComponent<PointerTarget*>();
        target->Clicked = [onClick = std::move(onClick)]() {
            UIElements::PlayClickSound();
            if (onClick) onClick();
        };
        target->Hovered = [self, bgSafe, bgRect, tooltip](bool hovered) {
            if (bgSafe) bgSafe->set_color(hovered ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
            if (!self) return;
            if (hovered)
            {
                if (bgRect) self->ShowTooltip(bgRect.ptr(), [tooltip]() { return tooltip; });
            }
            else
            {
                self->HideTooltip(bgRect ? bgRect.ptr() : nullptr);
            }
        };
    }

    void ReplayHandPanel::BuildTooltip(UnityEngine::RectTransform* root)
    {
        if (!root) return;
        UnityEngine::Vector2 initialSize{16.0f, 3.6f};
        _tooltip = UIElements::CreateRect(root, "Tooltip", {0.0f, 0.0f}, initialSize);
        _tooltipFill = UIElements::CreateImage(_tooltip.ptr(), "Fill", {0.0f, 0.0f}, initialSize);
        if (_materials) _materials->ConfigureRoundedRect(_tooltipFill.ptr(), 0.85f);
        _tooltipFill->set_color(PopoverFill);
        _tooltipBorder = UIElements::CreateImage(_tooltip.ptr(), "Border", {0.0f, 0.0f}, initialSize);
        if (_materials) _materials->ConfigureOutlinedRect(_tooltipBorder.ptr(), 0.85f);
        _tooltipBorder->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.55f));
        _tooltipText = UIElements::CreateText(_tooltip.ptr(), "Text", {0.0f, 0.0f}, {14.0f, 3.0f}, 2.2f, TMPro::TextAlignmentOptions::Capline);
        _tooltipText->set_fontStyle(TMPro::FontStyles::Bold);
        _tooltipText->set_color(LeaderboardStyle::Foreground);
        _tooltip->get_gameObject()->SetActive(false);
    }

    void ReplayHandPanel::AttachTooltip(Core::Presentation::BSML::ScoreSaberButton* button, std::function<std::string()> provider)
    {
        if (!button) return;
        auto buttonTransform = button->get_transform();
        auto* targetRect = buttonTransform ? i2c::try_cast<UnityEngine::RectTransform*>(buttonTransform.ptr()) : nullptr;
        if (!targetRect) return;

        auto* listener = button->get_gameObject()->AddComponent<ReplayHoverListener*>();
        SafePtrUnity<ReplayHandPanel> self(this);
        SafePtrUnity<UnityEngine::RectTransform> rectSafe(targetRect);
        listener->Hovered = [self, rectSafe, provider = std::move(provider)](bool hovered) {
            if (!self) return;
            if (hovered)
            {
                if (rectSafe) self->ShowTooltip(rectSafe.ptr(), provider);
            }
            else
            {
                self->HideTooltip(rectSafe ? rectSafe.ptr() : nullptr);
            }
        };
    }

    void ReplayHandPanel::ShowTooltip(UnityEngine::RectTransform* target, std::function<std::string()> provider)
    {
        if (!_tooltip || !target || !provider) return;
        _tooltipTarget = target;
        _tooltipProvider = std::move(provider);
        RefreshTooltipText();
    }

    void ReplayHandPanel::RefreshTooltipText()
    {
        if (!_tooltip || !_tooltipTarget || !_tooltipProvider || !_tooltipText) return;

        std::string text = _tooltipProvider();
        if (text.empty())
        {
            HideTooltip();
            return;
        }

        bool newlyShown = !_tooltip->get_gameObject()->get_activeSelf();
        if (newlyShown)
        {
            _tooltip->get_gameObject()->SetActive(true);
            if (_animator) _animator->Fade(_tooltip.ptr(), 0.0f, 1.0f, Core::Presentation::UIAnimator::Quick);
        }

        _tooltip->SetAsLastSibling();
        StringW str(text);
        _tooltipText->set_text(str);
        float width = std::max(8.0f, _tooltipText->GetPreferredValues(str).x + 2.6f);
        UnityEngine::Vector2 size{width, 3.6f};
        _tooltip->set_sizeDelta(size);
        if (_tooltipFill) _tooltipFill->get_rectTransform()->set_sizeDelta(size);
        if (_tooltipBorder) _tooltipBorder->get_rectTransform()->set_sizeDelta(size);
        _tooltipText->get_rectTransform()->set_sizeDelta({width - 1.6f, 3.0f});

        auto root = get_rectTransform();
        auto targetRect = _tooltipTarget->get_rect();
        UnityEngine::Vector3 topCenter = _tooltipTarget->TransformPoint({0.0f, targetRect.get_yMax(), 0.0f});
        UnityEngine::Vector3 bottomCenter = _tooltipTarget->TransformPoint({0.0f, targetRect.get_yMin(), 0.0f});
        UnityEngine::Vector3 localTop = root->InverseTransformPoint(topCenter);
        UnityEngine::Vector3 localBottom = root->InverseTransformPoint(bottomCenter);
        float halfWidth = width * 0.5f;
        float maxX = PanelWidth * 0.5f - halfWidth - 1.0f;
        float clampedX = maxX > 0.0f ? std::clamp(localTop.x, -maxX, maxX) : 0.0f;
        bool placeBelow = localTop.y + size.y + 1.1f > PanelHeight * 0.5f - 0.8f;
        float y = placeBelow
            ? localBottom.y - size.y * 0.5f - 0.9f
            : localTop.y + size.y * 0.5f + 0.9f;
        _tooltip->set_localPosition({clampedX, y, -0.1f});
    }

    void ReplayHandPanel::HideTooltip(UnityEngine::RectTransform* target)
    {
        if (target && (!_tooltipTarget || _tooltipTarget.ptr() != target)) return;
        _tooltipTarget = nullptr;
        _tooltipProvider = nullptr;
        if (_tooltip)
        {
            _tooltip->get_gameObject()->SetActive(false);
        }
    }

    void ReplayHandPanel::OnDestroy()
    {
        _timelineView.reset();
        _loopOption.reset();
        _speedOptions.clear();
        _viewOptions.clear();
        _buttons.clear();
        if (_floatingScreen)
        {
            UnityEngine::Object::Destroy(_floatingScreen->get_gameObject());
            _floatingScreen = nullptr;
        }
    }
}
