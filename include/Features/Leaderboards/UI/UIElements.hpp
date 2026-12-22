#pragma once
#include "Utils/SafePtr.hpp"
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ModalView.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerClickHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/Vector2.hpp>
#include <bsml/shared/BSML/Components/Keyboard/ModalKeyboard.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <optional>
#include <string>
#include <string_view>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Leaderboards::UI,
    PointerTarget,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerClickHandler*,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerClick, &UnityEngine::EventSystems::IPointerClickHandler::OnPointerClick, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_CTOR(ctor);

  public:
    std::function<void()> Clicked;
    std::function<void(bool)> Hovered;
};

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, StatCard, System::Object) {
    DECLARE_INSTANCE_FIELD(HMUI::CurvedTextMeshPro*, value);
    DECLARE_INSTANCE_METHOD(StringW, get_label);
    DECLARE_CTOR(ctor, StringW label);

  public:
    UnityEngine::Component* Card() const;
    void Set(std::string_view text, std::optional<UnityEngine::Color> color = std::nullopt);

  private:
    std::string _label;
};

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace UIElements
    {
        constexpr float DigitBaselineOffset = -0.088f;
        constexpr float DefaultSkew = 0.18f;

        void Skew(HMUI::ImageView* image, float skew = DefaultSkew);
        UnityEngine::RectTransform* CreateRect(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size);
        UnityEngine::RectTransform* CreateFreeRect(UnityEngine::RectTransform* stack, std::string_view name);
        void Stretch(UnityEngine::RectTransform* rect, float inset = 0.0f);
        void Stretch(UnityEngine::RectTransform* rect, float insetX, float insetY);
        void PlayClickSound();
        void FixModalKeyboard(BSML::ModalKeyboard* modalKeyboard);
        void ShowModal(HMUI::ModalView* modal, bool animated = true, bool moveToCenter = true, std::optional<int> minSortingOrder = std::nullopt, std::function<void()> position = nullptr);
        void HideModalImmediate(HMUI::ModalView* modal);
        HMUI::ImageView* CreateImage(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size);
        HMUI::CurvedTextMeshPro* CreateText(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size, float fontSize, TMPro::TextAlignmentOptions alignment);
        HMUI::CurvedTextMeshPro* CreateNumber(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 position, UnityEngine::Vector2 size, float fontSize, TMPro::TextAlignmentOptions alignment);
        void FixTextSize(HMUI::CurvedTextMeshPro* text, float width, float height);
        void AddCardBackground(UnityEngine::RectTransform* host, Core::Presentation::ScoreSaberUIMaterials* materials, float radius);
        void AddPillBackground(UnityEngine::RectTransform* host, float height, Core::Presentation::ScoreSaberUIMaterials* materials, UnityEngine::Color accent);
        HMUI::ImageView* CreateDeviceImage(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 size);
        HMUI::ImageView* CreateAvatar(UnityEngine::RectTransform* parent, UnityEngine::Vector2 position, float size);
    }

    class StatChip
    {
      public:
        StatChip(UnityEngine::RectTransform* parent, std::string_view name, float height, float fontSize, std::optional<float> width = std::nullopt, TMPro::TextAlignmentOptions alignment = TMPro::TextAlignmentOptions::Center, std::optional<float> maxWidth = std::nullopt);

        float Width() const;
        UnityEngine::RectTransform* Root() const { return _root.ptr(); }
        void SetLabelled(std::string_view label, std::string_view value, UnityEngine::Color accent);
        void SetPosition(UnityEngine::Vector2 position);
        void Set(std::string_view text, UnityEngine::Color accent, std::optional<UnityEngine::Color> textColor = std::nullopt);
        void SetX(float x);
        void SetActive(bool active);

      private:
        void SetSize(UnityEngine::Vector2 size);

        SafePtrUnity<UnityEngine::RectTransform> _root;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _text;
        SafePtrUnity<UnityEngine::UI::LayoutElement> _layout;
        std::optional<float> _fixedWidth;
        std::optional<float> _maxWidth;
    };
}
