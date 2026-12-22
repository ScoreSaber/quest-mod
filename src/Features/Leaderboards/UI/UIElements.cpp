#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include "logging.hpp"

#include <GlobalNamespace/BasicUIAudioManager.hpp>
#include <GlobalNamespace/PlatformLeaderboardViewController.hpp>
#include <HMUI/HoverHint.hpp>
#include <HMUI/PanelAnimation.hpp>
#include <HMUI/UIKeyboardKey.hpp>
#include <TMPro/FontStyles.hpp>
#include <TMPro/TMP_Text.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/CanvasGroup.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Resources.hpp>
#include <UnityEngine/UI/Outline.hpp>
#include <bsml/shared/BSML-Lite.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <fmt/format.h>

#include <algorithm>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, PointerTarget);
DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, StatCard);

namespace ScoreSaber::Features::Leaderboards::UI
{
    void PointerTarget::ctor()
    {
        INVOKE_CTOR();
    }

    void PointerTarget::OnPointerClick(UnityEngine::EventSystems::PointerEventData*)
    {
        if (!Clicked)
        {
            return;
        }
        try
        {
            Clicked();
        }
        catch (const std::exception& ex)
        {
            ERROR("PointerTarget click failed: {}", ex.what());
        }
    }

    void PointerTarget::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        if (Hovered)
        {
            Hovered(true);
        }
    }

    void PointerTarget::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        if (Hovered)
        {
            Hovered(false);
        }
    }

    void StatCard::ctor(StringW label)
    {
        INVOKE_CTOR();
        _label = label ? static_cast<std::string>(label) : "";
    }

    StringW StatCard::get_label()
    {
        return StringW(_label);
    }

    UnityEngine::Component* StatCard::Card() const
    {
        return value && value->get_transform() ? value->get_transform()->get_parent() : nullptr;
    }

    void StatCard::Set(std::string_view text, std::optional<UnityEngine::Color> color)
    {
        if (!value)
        {
            return;
        }
        value->set_text(StringW(text));
        value->set_color(color.value_or(LeaderboardStyle::Foreground));
    }

    namespace UIElements
    {
        namespace
        {
            constexpr float BlockerWidth = 860.0f;
            constexpr float BlockerHeight = 600.0f;

            HMUI::ImageView* AddBackgroundLayer(UnityEngine::RectTransform* host, std::string_view name, float inset)
            {
                auto* layer = CreateImage(host, name, {0.0f, 0.0f}, {0.0f, 0.0f});
                Stretch(layer->get_rectTransform(), inset);
                layer->get_transform()->SetAsFirstSibling();
                auto* le = layer->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
                le->set_ignoreLayout(true);
                return layer;
            }
        }

        void Skew(HMUI::ImageView* image, float skew)
        {
            if (!image)
            {
                return;
            }
            image->_skew = skew;
            image->SetVerticesDirty();
        }

        UnityEngine::RectTransform* CreateRect(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size)
        {
            auto* go = UnityEngine::GameObject::New_ctor(StringW(name));
            go->set_layer(5);
            auto* rect = go->AddComponent<UnityEngine::RectTransform*>();
            if (parent)
            {
                rect->SetParent(parent, false);
            }
            rect->set_anchorMin({0.5f, 0.5f});
            rect->set_anchorMax({0.5f, 0.5f});
            rect->set_anchoredPosition(position);
            rect->set_sizeDelta(size);
            return rect;
        }

        UnityEngine::RectTransform* CreateFreeRect(UnityEngine::RectTransform* stack, std::string_view name)
        {
            auto* rect = CreateRect(stack, name, {0.0f, 0.0f}, {0.0f, 0.0f});
            Stretch(rect);
            return rect;
        }

        void Stretch(UnityEngine::RectTransform* rect, float inset)
        {
            Stretch(rect, inset, inset);
        }

        void Stretch(UnityEngine::RectTransform* rect, float insetX, float insetY)
        {
            if (!rect)
            {
                return;
            }
            rect->set_anchorMin({0.0f, 0.0f});
            rect->set_anchorMax({1.0f, 1.0f});
            rect->set_offsetMin({insetX, insetY});
            rect->set_offsetMax({-insetX, -insetY});
        }

        void PlayClickSound()
        {
            static SafePtrUnity<GlobalNamespace::BasicUIAudioManager> audioManager;
            if (!audioManager)
            {
                auto all = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::BasicUIAudioManager*>();
                if (all && all.size() > 0)
                {
                    audioManager = all[0];
                }
            }
            if (audioManager)
            {
                audioManager->HandleButtonClickEvent();
            }
        }

        void FixModalKeyboard(BSML::ModalKeyboard* modalKeyboard)
        {
            if (!modalKeyboard)
            {
                return;
            }

            auto strayKeys = modalKeyboard->GetComponentsInChildren<HMUI::UIKeyboardKey*>(true);
            if (strayKeys)
            {
                for (auto* stray : strayKeys)
                {
                    if (stray)
                    {
                        stray->_dontSetText = true;
                        UnityEngine::Object::DestroyImmediate(stray);
                    }
                }
            }

            if (auto* kb = modalKeyboard->keyboard; kb && kb->keys)
            {
                int count = kb->keys->get_Count();
                bool upper = kb->shift || kb->caps;
                for (int i = 0; i < count; ++i)
                {
                    auto* key = kb->keys->get_Item(i);
                    if (!key || !key->button) continue;
                    StringW label = (upper && key->shifted && !static_cast<std::string>(key->shifted).empty())
                        ? key->shifted
                        : key->name;
                    if (!label || static_cast<std::string>(label).empty())
                    {
                        label = key->value;
                    }
                    if (label)
                    {
                        if (auto* txt = key->button->GetComponentInChildren<TMPro::TMP_Text*>(true))
                        {
                            txt->set_text(label);
                        }
                    }
                }
            }
        }

        void ShowModal(HMUI::ModalView* modal, bool animated, bool moveToCenter, std::optional<int> minSortingOrder, std::function<void()> position)
        {
            if (!modal)
            {
                return;
            }

            if (auto* modalKeyboard = modal->GetComponent<BSML::ModalKeyboard*>())
            {
                FixModalKeyboard(modalKeyboard);
            }

            if (auto* animation = modal->GetComponent<HMUI::PanelAnimation*>())
            {
                UnityEngine::Object::DestroyImmediate(animation);
            }

            modal->Show(animated, moveToCenter, nullptr);
            if (position)
            {
                position();
            }
            else if (moveToCenter)
            {
                if (auto* rect = modal->GetComponent<UnityEngine::RectTransform*>())
                {
                    rect->set_anchorMin({0.5f, 0.5f});
                    rect->set_anchorMax({0.5f, 0.5f});
                    rect->set_pivot({0.5f, 0.5f});
                    auto pos = rect->get_localPosition();
                    if (auto* parentRect = rect->get_parent() ? rect->get_parent()->GetComponent<UnityEngine::RectTransform*>() : nullptr)
                    {
                        auto center = parentRect->get_rect().get_center();
                        float offsetX = 0.0f;
                        float offsetY = 0.0f;
                        if (parentRect->GetComponent<GlobalNamespace::PlatformLeaderboardViewController*>())
                        {
                            offsetX = 5.0f;
                            offsetY = 8.0f;
                        }
                        rect->set_localPosition({center.x + offsetX, center.y + offsetY, pos.z});
                    }
                    else
                    {
                        rect->set_anchoredPosition({0.0f, 0.0f});
                    }
                }
            }

            UnityEngine::GameObject* blocker = modal->_blockerGO;
            if (blocker)
            {
                auto* blockerRect = blocker->GetComponent<UnityEngine::RectTransform*>();
                blockerRect->set_anchorMin({0.5f, 0.5f});
                blockerRect->set_anchorMax({0.5f, 0.5f});
                blockerRect->set_pivot({0.5f, 0.5f});
                blockerRect->set_anchoredPosition({0.0f, 0.0f});
                blockerRect->set_sizeDelta({BlockerWidth, BlockerHeight});
            }

            if (minSortingOrder.has_value())
            {
                if (auto* modalCanvas = modal->GetComponent<UnityEngine::Canvas*>())
                {
                    modalCanvas->set_overrideSorting(true);
                    int order = std::max(modalCanvas->get_sortingOrder(), *minSortingOrder);
                    modalCanvas->set_sortingOrder(order);
                    if (blocker)
                    {
                        if (auto* blockerCanvas = blocker->GetComponent<UnityEngine::Canvas*>())
                        {
                            blockerCanvas->set_overrideSorting(true);
                            blockerCanvas->set_sortingOrder(order - 1);
                        }
                    }
                }
            }
        }

        void HideModalImmediate(HMUI::ModalView* modal)
        {
            if (!modal)
            {
                return;
            }

            if (auto* animation = modal->GetComponent<HMUI::PanelAnimation*>())
            {
                UnityEngine::Object::DestroyImmediate(animation);
            }

            if (modal->get_isShown())
            {
                modal->Hide(false, nullptr);
            }

            if (modal->_blockerGO)
            {
                UnityEngine::Object::Destroy(modal->_blockerGO.ptr());
                modal->_blockerGO = nullptr;
            }

            if (modal->_parentCanvasGroup)
            {
                modal->_parentCanvasGroup->set_alpha(1.0f);
            }

            if (modal->_previousParent && modal->get_transform()->get_parent().ptr() != modal->_previousParent.ptr())
            {
                modal->get_transform()->SetParent(modal->_previousParent.ptr(), true);
            }

            if (modal->get_gameObject()->get_activeSelf())
            {
                modal->get_gameObject()->SetActive(false);
            }
        }

        HMUI::ImageView* CreateImage(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size)
        {
            auto* rect = CreateRect(parent, name, position, size);
            auto* image = rect->get_gameObject()->AddComponent<HMUI::ImageView*>();
            image->set_material(BSML::Helpers::GetUINoGlowMat());
            image->set_sprite(BSML::Utilities::ImageResources::GetBlankSprite());
            image->set_raycastTarget(false);
            return image;
        }

        HMUI::CurvedTextMeshPro* CreateText(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size, float fontSize, TMPro::TextAlignmentOptions alignment)
        {
            auto* text = BSML::Lite::CreateText(parent, "", TMPro::FontStyles::Normal, fontSize, position, size);
            text->set_name(StringW(name));
            text->set_color(LeaderboardStyle::Foreground);
            text->set_alignment(alignment);
            text->set_maxVisibleLines(1);
            text->set_enableWordWrapping(false);
            text->set_raycastTarget(false);
            return text;
        }

        HMUI::CurvedTextMeshPro* CreateNumber(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size, float fontSize, TMPro::TextAlignmentOptions alignment)
        {
            return CreateText(parent, name, {position.x, position.y + fontSize * DigitBaselineOffset}, size, fontSize, alignment);
        }

        void FixTextSize(HMUI::CurvedTextMeshPro* text, float width, float height)
        {
            if (!text)
            {
                return;
            }
            auto* layout = text->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (!layout)
            {
                layout = text->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
            }
            layout->set_preferredWidth(width);
            layout->set_preferredHeight(height);
        }

        void AddCardBackground(UnityEngine::RectTransform* host, Core::Presentation::ScoreSaberUIMaterials* materials, float radius)
        {
            if (!host || !materials)
            {
                return;
            }
            auto* border = AddBackgroundLayer(host, "CardBorder", 0.0f);
            auto* fill = AddBackgroundLayer(host, "CardFill", 0.0f);
            materials->ConfigureRoundedRect(fill, radius);
            materials->ConfigureOutlinedRect(border, radius);
            fill->set_color(LeaderboardStyle::Card);
            border->set_color(LeaderboardStyle::Hairline);
        }

        void AddPillBackground(UnityEngine::RectTransform* host, float height, Core::Presentation::ScoreSaberUIMaterials* materials, UnityEngine::Color accent)
        {
            (void)height;
            if (!host || !materials)
            {
                return;
            }
            constexpr float cornerRadius = 0.85f;
            constexpr float borderWidth = 0.14f;
            auto* fill = AddBackgroundLayer(host, "PillFill", borderWidth);
            auto* border = AddBackgroundLayer(host, "PillBorder", 0.0f);
            materials->ConfigureRoundedRect(border, cornerRadius);
            materials->ConfigureRoundedRect(fill, std::max(0.4f, cornerRadius - borderWidth));
            Skew(border);
            Skew(fill);
            border->set_color(LeaderboardStyle::WithAlpha(accent, 0.26f));
            auto fillTint = UnityEngine::Color::Lerp({0.03f, 0.05f, 0.09f, 1.0f}, accent, 0.09f);
            fill->set_color(LeaderboardStyle::WithAlpha(fillTint, 0.68f));
        }

        HMUI::ImageView* CreateDeviceImage(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 size)
        {
            auto* image = CreateImage(parent, name, {0.0f, 0.0f}, size);
            image->set_preserveAspect(true);
            image->set_color(LeaderboardStyle::Muted);
            image->set_raycastTarget(true);
            Skew(image);
            BSML::Lite::AddHoverHint(image->get_gameObject(), "");
            return image;
        }

        HMUI::ImageView* CreateAvatar(UnityEngine::RectTransform* parent, UnityEngine::Vector2 position, float size)
        {
            auto* avatar = CreateImage(parent, "Avatar", position, {size, size});
            Skew(avatar);
            auto* outline = avatar->get_gameObject()->AddComponent<UnityEngine::UI::Outline*>();
            outline->set_effectColor(LeaderboardStyle::WithAlpha(LeaderboardStyle::Border, 0.8f));
            outline->set_effectDistance({0.08f, -0.08f});
            outline->set_useGraphicAlpha(false);
            return avatar;
        }
    }

    StatChip::StatChip(UnityEngine::RectTransform* parent, std::string_view name, float height, float fontSize, std::optional<float> width, TMPro::TextAlignmentOptions alignment, std::optional<float> maxWidth)
        : _fixedWidth(width)
        , _maxWidth(maxWidth)
    {
        UnityEngine::Vector2 size {width.value_or(height), height};
        auto* root = UIElements::CreateRect(parent, name, {0.0f, 0.0f}, size);
        _root = root;
        _layout = root->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
        _text = UIElements::CreateText(root, "Text", {0.0f, 0.0f}, size, fontSize, alignment);
        UIElements::Stretch(_text->get_rectTransform());
        _text->get_rectTransform()->set_anchoredPosition({0.0f, fontSize * UIElements::DigitBaselineOffset});
        _text->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
        if (_maxWidth.has_value())
        {
            _text->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        }
        SetSize(size);
    }

    float StatChip::Width() const
    {
        return _root ? _root->get_sizeDelta().x : 0.0f;
    }

    void StatChip::SetLabelled(std::string_view label, std::string_view value, UnityEngine::Color accent)
    {
        if (accent.r == LeaderboardStyle::Border.r && accent.g == LeaderboardStyle::Border.g && accent.b == LeaderboardStyle::Border.b && accent.a == LeaderboardStyle::Border.a)
        {
            Set(fmt::format("<color={}>{}</color>  {}", LeaderboardStyle::MutedHex, label, value), LeaderboardStyle::Foreground);
            return;
        }
        std::string valueColor = LeaderboardStyle::ToHtmlRgb(accent);
        Set(fmt::format("<color={}>{}</color>  <color={}>{}</color>", LeaderboardStyle::MutedHex, label, valueColor, value), accent, LeaderboardStyle::Foreground);
    }

    void StatChip::SetPosition(UnityEngine::Vector2 position)
    {
        if (_root)
        {
            _root->set_anchoredPosition(position);
        }
    }

    void StatChip::Set(std::string_view text, UnityEngine::Color accent, std::optional<UnityEngine::Color> textColor)
    {
        if (!_root || !_text)
        {
            return;
        }
        constexpr float HorizontalPadding = 0.7f;
        StringW str(text);
        _text->set_text(str);
        _text->set_color(textColor.value_or(accent));
        if (!_fixedWidth.has_value())
        {
            _text->ForceMeshUpdate(true, true);
            float preferred = _text->GetPreferredValues(str).x + HorizontalPadding * 2.0f;
            float clamped = _maxWidth.has_value() ? std::min(preferred, *_maxWidth) : preferred;
            SetSize({clamped, _root->get_sizeDelta().y});
        }
    }

    void StatChip::SetX(float x)
    {
        if (_root)
        {
            auto pos = _root->get_anchoredPosition();
            _root->set_anchoredPosition({x, pos.y});
        }
    }

    void StatChip::SetActive(bool active)
    {
        if (_root)
        {
            _root->get_gameObject()->SetActive(active);
        }
    }

    void StatChip::SetSize(UnityEngine::Vector2 size)
    {
        if (_root)
        {
            _root->set_sizeDelta(size);
        }
        if (_layout)
        {
            _layout->set_minWidth(size.x);
            _layout->set_minHeight(size.y);
            _layout->set_preferredWidth(size.x);
            _layout->set_preferredHeight(size.y);
        }
    }
}
