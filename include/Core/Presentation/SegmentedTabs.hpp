#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"

#include <HMUI/ImageView.hpp>
#include <HMUI/Interactable.hpp>
#include <HMUI/SegmentedControlCell.hpp>
#include <HMUI/SelectableCell.hpp>
#include <HMUI/TextSegmentedControl.hpp>
#include <System/Action_2.hpp>
#include <System/Action_3.hpp>
#include <System/Object.hpp>
#include <TMPro/TextMeshProUGUI.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/Material.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <custom-types/shared/macros.hpp>

#include "Utils/DelegateUtils.hpp"

#include <string>
#include <vector>

namespace ScoreSaber::Core::Presentation
{
    struct SegmentedSpriteStyle
    {
        UnityW<UnityEngine::Sprite> sprite;
        UnityW<UnityEngine::Material> material;
        UnityEngine::UI::Image::Type type = UnityEngine::UI::Image::Type::Simple;
        float pixelsPerUnitMultiplier = 1.0f;
        bool fillCenter = true;

        static SegmentedSpriteStyle Capture(HMUI::ImageView* image);
        void Apply(HMUI::ImageView* target);
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Presentation, SegmentedTabCellVisuals, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_METHOD(void, OnEnable);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    void Configure(HMUI::SegmentedControlCell* cell);

  private:
    void ApplyState();

    SafePtrUnity<HMUI::SegmentedControlCell> _cell;
    SafePtrUnity<HMUI::ImageView> _background;
    SafePtrUnity<TMPro::TextMeshProUGUI> _text;
    bool _subscribed = false;
    DelegateUtils::DelegateW<System::Action_3<UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType, System::Object*>> _selectionDelegate;
    DelegateUtils::DelegateW<System::Action_2<UnityW<HMUI::SelectableCell>, HMUI::SelectableCell::TransitionType>> _highlightDelegate;
    DelegateUtils::DelegateW<System::Action_2<UnityW<HMUI::Interactable>, bool>> _interactableDelegate;
};

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Core::Presentation,
    SegmentedTabButtonVisuals,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnEnable);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_CTOR(ctor);

  public:
    void Configure(BSML::ScoreSaberButton* button, SegmentedSpriteStyle middleStyle, SegmentedSpriteStyle endStyle);
    void SetState(bool accent, bool useEndCap);

  private:
    void ApplyShape();
    void ApplyColors();

    SafePtrUnity<BSML::ScoreSaberButton> _button;
    SegmentedSpriteStyle _middleStyle;
    SegmentedSpriteStyle _endStyle;
    bool _accent = false;
    bool _useEndCap = true;
    bool _hovered = false;
};

namespace ScoreSaber::Core::Presentation::SegmentedTabs
{
    void Configure(HMUI::TextSegmentedControl* control, const std::vector<std::string>& labels, float fontSize, float width, float height);
    void AttachSearch(HMUI::TextSegmentedControl* control, BSML::ScoreSaberButton* searchButton, BSML::ScoreSaberButton* clearButton);
    void UpdateSearch(BSML::ScoreSaberButton* searchButton, BSML::ScoreSaberButton* clearButton, bool hasSearch);
}
