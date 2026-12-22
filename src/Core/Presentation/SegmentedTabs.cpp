#include "Core/Presentation/SegmentedTabs.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include <GlobalNamespace/BaseStateTransition.hpp>
#include <GlobalNamespace/SelectableStateController.hpp>
#include <HMUI/SelectableCellStaticAnimations.hpp>
#include <HMUI/TextSegmentedControlCell.hpp>
#include <System/Collections/Generic/IReadOnlyCollection_1.hpp>
#include <System/Collections/Generic/IReadOnlyList_1.hpp>
#include <System/Collections/Generic/List_1.hpp>
#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/TextAnchor.hpp>
#include <UnityEngine/UI/ContentSizeFitter.hpp>
#include <UnityEngine/UI/HorizontalLayoutGroup.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/Vector2.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

DEFINE_TYPE(ScoreSaber::Core::Presentation, SegmentedTabCellVisuals);
DEFINE_TYPE(ScoreSaber::Core::Presentation, SegmentedTabButtonVisuals);

namespace ScoreSaber::Core::Presentation
{
    using namespace Features::Leaderboards::UI;

    namespace
    {
        const UnityEngine::Color GlassTop{1.0f, 1.0f, 1.0f, 0.11f};
        const UnityEngine::Color GlassBottom{1.0f, 1.0f, 1.0f, 0.08f};
        const UnityEngine::Color HoverTop = LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.28f);
        const UnityEngine::Color HoverBottom = LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.18f);
        const UnityEngine::Color DisabledTop{1.0f, 1.0f, 1.0f, 0.05f};
        const UnityEngine::Color DisabledBottom{1.0f, 1.0f, 1.0f, 0.03f};
        const UnityEngine::Color AccentTop{1.0f, 0.85f, 0.12f, 1.0f};
        const UnityEngine::Color AccentBottom{0.93f, 0.74f, 0.02f, 1.0f};
        const UnityEngine::Color SeparatorColor{1.0f, 1.0f, 1.0f, 0.18f};
        const UnityEngine::Color ContentNormal{0.95f, 0.97f, 1.0f, 0.88f};
        const UnityEngine::Color ContentDisabled{0.66f, 0.72f, 0.82f, 0.40f};

        bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle)
        {
            if (needle.empty()) return true;
            if (needle.size() > haystack.size()) return false;
            auto it = std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end(), [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
            });
            return it != haystack.end();
        }

        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }

        void ApplyVerticalGradient(HMUI::ImageView* image, UnityEngine::Color top, UnityEngine::Color bottom)
        {
            if (!image) return;
            image->set_color(UnityEngine::Color::get_white());
            image->set_gradient(true);
            image->set_color0(top);
            image->set_color1(bottom);
            image->_gradientDirection = HMUI::ImageView::GradientDirection::Vertical;
            image->SetVerticesDirty();
        }

        HMUI::ImageView* FindCellBackground(HMUI::SegmentedControlCell* cell)
        {
            if (!cell) return nullptr;
            auto images = cell->GetComponentsInChildren<HMUI::ImageView*>(true);
            if (!images || images.size() == 0) return nullptr;
            for (auto* image : images)
            {
                if (!image) continue;
                std::string name = static_cast<std::string>(image->get_gameObject()->get_name());
                if (EqualsIgnoreCase(name, "BG") || ContainsIgnoreCase(name, "Background"))
                {
                    return image;
                }
            }
            return images[0];
        }

        void EnsureLeftSeparator(UnityEngine::RectTransform* host)
        {
            if (!host) return;
            HMUI::ImageView* separator = nullptr;
            if (auto existing = host->Find("SegmentSeparator"))
            {
                separator = existing->GetComponent<HMUI::ImageView*>();
            }
            if (!separator)
            {
                separator = UIElements::CreateImage(host, "SegmentSeparator", {0.0f, 0.0f}, {0.0f, 0.0f});
                auto* le = separator->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
                le->set_ignoreLayout(true);
            }

            auto rect = separator->get_rectTransform();
            rect->set_anchorMin({0.0f, 0.0f});
            rect->set_anchorMax({0.0f, 1.0f});
            rect->set_pivot({0.0f, 0.5f});
            rect->set_offsetMin({0.0f, 0.0f});
            rect->set_offsetMax({0.2f, 0.0f});
            separator->set_color(SeparatorColor);
            separator->set_gradient(false);
            separator->set_raycastTarget(false);
            UIElements::Skew(separator);
        }

        void AttachButton(BSML::ScoreSaberButton* button, const SegmentedSpriteStyle& middleStyle, const SegmentedSpriteStyle& endStyle, bool italicLabel)
        {
            if (!button || !button->Background) return;

            button->Background->set_defaultColor(UnityEngine::Color::get_white());
            button->Background->set_highlightColor(UnityEngine::Color::get_white());
            if (italicLabel && button->Label)
            {
                button->Label->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            }
            if (button->IconLayout)
            {
                button->IconLayout->set_preferredWidth(2.4f);
                button->IconLayout->set_preferredHeight(2.4f);
            }

            EnsureLeftSeparator(button->GetComponent<UnityEngine::RectTransform*>());
            auto* visuals = button->GetComponent<SegmentedTabButtonVisuals*>();
            if (!visuals)
            {
                visuals = button->get_gameObject()->AddComponent<SegmentedTabButtonVisuals*>();
            }
            visuals->Configure(button, middleStyle, endStyle);
        }
    }

    SegmentedSpriteStyle SegmentedSpriteStyle::Capture(HMUI::ImageView* image)
    {
        SegmentedSpriteStyle style;
        if (!image) return style;
        style.sprite = image->get_sprite().ptr();
        style.material = image->get_material().ptr();
        style.type = image->get_type();
        style.pixelsPerUnitMultiplier = image->get_pixelsPerUnitMultiplier();
        style.fillCenter = image->get_fillCenter();
        return style;
    }

    void SegmentedSpriteStyle::Apply(HMUI::ImageView* target)
    {
        if (!target || !sprite) return;
        target->set_overrideSprite(nullptr);
        target->set_sprite(sprite.ptr());
        if (material)
        {
            target->set_material(material.ptr());
        }
        target->set_type(type);
        target->set_pixelsPerUnitMultiplier(pixelsPerUnitMultiplier);
        target->set_fillCenter(fillCenter);
        UIElements::Skew(target);
        target->SetAllDirty();
    }

    void SegmentedTabCellVisuals::ctor()
    {
        INVOKE_CTOR();
    }

    void SegmentedTabCellVisuals::Configure(HMUI::SegmentedControlCell* cell)
    {
        _cell = cell;
        if (!cell) return;

        if (auto anims = cell->GetComponentsInChildren<HMUI::SelectableCellStaticAnimations*>(true))
        {
            for (auto* anim : anims)
            {
                if (anim) UnityEngine::Object::DestroyImmediate(anim);
            }
        }
        if (auto transitions = cell->GetComponentsInChildren<GlobalNamespace::BaseStateTransition*>(true))
        {
            for (auto* transition : transitions)
            {
                if (transition) UnityEngine::Object::DestroyImmediate(transition);
            }
        }
        if (auto controllers = cell->GetComponentsInChildren<GlobalNamespace::SelectableStateController*>(true))
        {
            for (auto* controller : controllers)
            {
                if (controller) UnityEngine::Object::DestroyImmediate(controller);
            }
        }

        if (auto textCell = il2cpp_utils::try_cast<HMUI::TextSegmentedControlCell>(cell).value_or(nullptr))
        {
            _text = textCell->_text.ptr();
        }
        else
        {
            _text = nullptr;
        }

        _background = FindCellBackground(cell);
        if (_background)
        {
            _background->get_gameObject()->SetActive(true);
            _background->set_enabled(true);
        }

        if (auto images = cell->GetComponentsInChildren<HMUI::ImageView*>(true))
        {
            for (auto* image : images)
            {
                if (!image) continue;
                std::string name = static_cast<std::string>(image->get_gameObject()->get_name());
                if (ContainsIgnoreCase(name, "Underline") || ContainsIgnoreCase(name, "Highlight"))
                {
                    image->get_gameObject()->SetActive(false);
                }
            }
        }

        if (_text)
        {
            _text->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            _text->set_alignment(TMPro::TextAlignmentOptions::Center);
            _text->set_enableWordWrapping(false);
            _text->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
            _text->set_raycastTarget(false);
            UIElements::Stretch(_text->get_rectTransform(), 1.2f, 0.0f);
        }

        if (!_subscribed)
        {
            _subscribed = true;
            SafePtrUnity<SegmentedTabCellVisuals> self(this);
            _selectionDelegate = std::function<void(UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType, System::Object*)>([self](UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType, System::Object*) {
                if (self) self->ApplyState();
            });
            _highlightDelegate = std::function<void(UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType)>([self](UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType) {
                if (self) self->ApplyState();
            });
            _interactableDelegate = std::function<void(UnityW<HMUI::Interactable>, bool)>([self](UnityW<HMUI::Interactable>, bool) {
                if (self) self->ApplyState();
            });
            _cell->add_selectionDidChangeEvent(_selectionDelegate->ptr());
            _cell->add_highlightDidChangeEvent(_highlightDelegate->ptr());
            _cell->add_interactableChangeEvent(_interactableDelegate->ptr());
        }

        ApplyState();
    }

    void SegmentedTabCellVisuals::OnEnable()
    {
        ApplyState();
    }

    void SegmentedTabCellVisuals::OnDestroy()
    {
        if (_cell && _subscribed)
        {
            _cell->remove_selectionDidChangeEvent(_selectionDelegate->ptr());
            _cell->remove_highlightDidChangeEvent(_highlightDelegate->ptr());
            _cell->remove_interactableChangeEvent(_interactableDelegate->ptr());
            _subscribed = false;
        }
    }

    void SegmentedTabCellVisuals::ApplyState()
    {
        if (!_cell) return;

        UnityEngine::Color top;
        UnityEngine::Color bottom;
        UnityEngine::Color textColor;
        if (!_cell->get_interactable())
        {
            top = DisabledTop;
            bottom = DisabledBottom;
            textColor = ContentDisabled;
        }
        else if (_cell->get_selected() && _cell->get_highlighted())
        {
            top = LeaderboardStyle::PrimaryHover;
            bottom = LeaderboardStyle::Primary;
            textColor = LeaderboardStyle::Background;
        }
        else if (_cell->get_selected())
        {
            top = AccentTop;
            bottom = AccentBottom;
            textColor = LeaderboardStyle::Background;
        }
        else if (_cell->get_highlighted())
        {
            top = HoverTop;
            bottom = HoverBottom;
            textColor = UnityEngine::Color::get_white();
        }
        else
        {
            top = GlassTop;
            bottom = GlassBottom;
            textColor = ContentNormal;
        }

        if (_background)
        {
            ApplyVerticalGradient(_background.ptr(), top, bottom);
        }
        if (_text)
        {
            _text->set_color(textColor);
        }
    }

    void SegmentedTabButtonVisuals::ctor()
    {
        INVOKE_CTOR();
    }

    void SegmentedTabButtonVisuals::Configure(BSML::ScoreSaberButton* button, SegmentedSpriteStyle middleStyle, SegmentedSpriteStyle endStyle)
    {
        _button = button;
        _middleStyle = std::move(middleStyle);
        _endStyle = std::move(endStyle);
        ApplyShape();
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::SetState(bool accent, bool useEndCap)
    {
        bool shapeChanged = _useEndCap != useEndCap;
        _accent = accent;
        _useEndCap = useEndCap;
        if (shapeChanged)
        {
            ApplyShape();
        }
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        _hovered = true;
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        _hovered = false;
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::OnEnable()
    {
        _hovered = false;
        ApplyShape();
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::OnDisable()
    {
        _hovered = false;
        ApplyColors();
    }

    void SegmentedTabButtonVisuals::ApplyShape()
    {
        if (_button && _button->Background)
        {
            (_useEndCap ? _endStyle : _middleStyle).Apply(_button->Background);
        }
    }

    void SegmentedTabButtonVisuals::ApplyColors()
    {
        if (!_button || !_button->Background) return;

        UnityEngine::Color top;
        UnityEngine::Color bottom;
        UnityEngine::Color content;
        if (_accent && _hovered)
        {
            top = LeaderboardStyle::PrimaryHover;
            bottom = LeaderboardStyle::Primary;
            content = LeaderboardStyle::Background;
        }
        else if (_accent)
        {
            top = AccentTop;
            bottom = AccentBottom;
            content = LeaderboardStyle::Background;
        }
        else if (_hovered)
        {
            top = HoverTop;
            bottom = HoverBottom;
            content = UnityEngine::Color::get_white();
        }
        else
        {
            top = GlassTop;
            bottom = GlassBottom;
            content = ContentNormal;
        }

        ApplyVerticalGradient(_button->Background, top, bottom);
        if (_button->Icon)
        {
            _button->Icon->set_color(content);
        }
        if (_button->Label)
        {
            _button->Label->set_color(content);
        }
    }

    namespace SegmentedTabs
    {
        void Configure(HMUI::TextSegmentedControl* control, const std::vector<std::string>& labels, float fontSize, float width, float height)
        {
            if (!control) return;

            control->get_gameObject()->SetActive(true);
            control->_fontSize = fontSize;
            control->_overrideCellSize = false;
            control->_hideCellBackground = false;

            if (auto* fitter = control->GetComponent<UnityEngine::UI::ContentSizeFitter*>())
            {
                UnityEngine::Object::DestroyImmediate(fitter);
            }

            auto* layoutElement = control->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (!layoutElement)
            {
                layoutElement = control->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
            }
            layoutElement->set_minWidth(width);
            layoutElement->set_preferredWidth(width);
            layoutElement->set_flexibleWidth(0.0f);
            layoutElement->set_minHeight(height);
            layoutElement->set_preferredHeight(height);
            layoutElement->set_flexibleHeight(0.0f);

            if (auto* rect = control->GetComponent<UnityEngine::RectTransform*>())
            {
                rect->set_sizeDelta({width, height});
            }

            if (auto* layout = control->GetComponent<UnityEngine::UI::HorizontalLayoutGroup*>())
            {
                layout->set_childControlWidth(true);
                layout->set_childControlHeight(true);
                layout->set_childForceExpandWidth(true);
                layout->set_childForceExpandHeight(true);
                layout->set_spacing(0.0f);
                layout->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
            }

            auto list = ListW<StringW>::New(static_cast<il2cpp_array_size_t>(labels.size()));
            for (const auto& label : labels)
            {
                list->Add(StringW(label));
            }
            control->SetTexts(reinterpret_cast<System::Collections::Generic::IReadOnlyList_1<StringW>*>(list.getPtr()), nullptr);

            if (auto* cells = control->get_cells())
            {
                auto* collection = reinterpret_cast<System::Collections::Generic::IReadOnlyCollection_1<UnityW<HMUI::SegmentedControlCell>>*>(cells);
                int count = collection->get_Count();
                for (int i = 0; i < count; ++i)
                {
                    auto cell = cells->get_Item(i);
                    if (!cell) continue;

                    auto* cellLayout = cell->GetComponent<UnityEngine::UI::LayoutElement*>();
                    if (!cellLayout)
                    {
                        cellLayout = cell->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
                    }
                    cellLayout->set_flexibleWidth(1.0f);
                    cellLayout->set_flexibleHeight(1.0f);
                    cellLayout->set_minWidth(0.0f);
                    cellLayout->set_minHeight(0.0f);

                    auto* visuals = cell->GetComponent<SegmentedTabCellVisuals*>();
                    if (!visuals)
                    {
                        visuals = cell->get_gameObject()->AddComponent<SegmentedTabCellVisuals*>();
                    }
                    visuals->Configure(cell.ptr());
                }
            }

            if (auto* separators = control->_separators)
            {
                int sepCount = separators->get_Count();
                for (int i = 0; i < sepCount; ++i)
                {
                    auto sep = separators->get_Item(i);
                    if (!sep) continue;

                    auto* sepLayout = sep->GetComponent<UnityEngine::UI::LayoutElement*>();
                    if (!sepLayout)
                    {
                        sepLayout = sep->AddComponent<UnityEngine::UI::LayoutElement*>();
                    }
                    sepLayout->set_minWidth(0.2f);
                    sepLayout->set_preferredWidth(0.2f);
                    sepLayout->set_flexibleWidth(0.0f);
                    sepLayout->set_flexibleHeight(1.0f);

                    if (auto images = sep->GetComponentsInChildren<UnityEngine::UI::Image*>(true))
                    {
                        for (auto* image : images)
                        {
                            if (!image) continue;
                            image->set_color(SeparatorColor);
                            if (auto imageView = il2cpp_utils::try_cast<HMUI::ImageView>(image).value_or(nullptr))
                            {
                                imageView->set_gradient(false);
                                UIElements::Skew(imageView);
                            }
                        }
                    }
                }
            }
        }

        void AttachSearch(HMUI::TextSegmentedControl* control, BSML::ScoreSaberButton* searchButton, BSML::ScoreSaberButton* clearButton)
        {
            if (!control || !searchButton) return;
            auto* cells = control->get_cells();
            if (!cells) return;
            auto* collection = reinterpret_cast<System::Collections::Generic::IReadOnlyCollection_1<UnityW<HMUI::SegmentedControlCell>>*>(cells);
            int count = collection->get_Count();
            if (count == 0) return;

            HMUI::ImageView* middleSource = count >= 3 ? FindCellBackground(cells->get_Item(1).ptr()) : nullptr;
            HMUI::ImageView* lastSource = FindCellBackground(cells->get_Item(count - 1).ptr());
            SegmentedSpriteStyle middleStyle = SegmentedSpriteStyle::Capture(middleSource ? middleSource : lastSource);
            SegmentedSpriteStyle endStyle = SegmentedSpriteStyle::Capture(lastSource);

            if (count >= 2 && lastSource)
            {
                middleStyle.Apply(lastSource);
            }

            AttachButton(searchButton, middleStyle, endStyle, true);
            if (clearButton)
            {
                AttachButton(clearButton, endStyle, endStyle, false);
            }
        }

        void UpdateSearch(BSML::ScoreSaberButton* searchButton, BSML::ScoreSaberButton* clearButton, bool hasSearch)
        {
            if (searchButton)
            {
                if (auto* searchVisuals = searchButton->GetComponent<SegmentedTabButtonVisuals*>())
                {
                    searchVisuals->SetState(hasSearch, !hasSearch);
                }
            }
            if (clearButton)
            {
                if (auto* clearVisuals = clearButton->GetComponent<SegmentedTabButtonVisuals*>())
                {
                    clearVisuals->SetState(false, true);
                }
            }
        }
    }
}
