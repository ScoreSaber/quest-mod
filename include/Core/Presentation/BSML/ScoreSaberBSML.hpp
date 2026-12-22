#pragma once
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/UI/HorizontalLayoutGroup.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <custom-types/shared/macros.hpp>

#include <string_view>

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Presentation::BSML, ScoreSaberPaletteHost, System::Object) {
    DECLARE_INSTANCE_FIELD(StringW, primary);
    DECLARE_INSTANCE_FIELD(StringW, primary_hover);
    DECLARE_INSTANCE_FIELD(StringW, foreground);
    DECLARE_INSTANCE_FIELD(StringW, muted);
    DECLARE_INSTANCE_FIELD(StringW, disabled);
    DECLARE_INSTANCE_FIELD(StringW, surface);
    DECLARE_INSTANCE_FIELD(StringW, overlay);
    DECLARE_INSTANCE_FIELD(StringW, avatar_ring);
    DECLARE_INSTANCE_FIELD(StringW, skeleton);
    DECLARE_INSTANCE_FIELD(StringW, clear);
    DECLARE_CTOR(ctor);
};

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Presentation::BSML, ScoreSaberGrid, UnityEngine::MonoBehaviour) {
    DECLARE_CTOR(ctor);
};

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Presentation::BSML, ScoreSaberButton, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(::BSML::ClickableImage*, Background);
    DECLARE_INSTANCE_FIELD(UnityEngine::UI::HorizontalLayoutGroup*, Content);
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, Icon);
    DECLARE_INSTANCE_FIELD(UnityEngine::UI::LayoutElement*, IconLayout);
    DECLARE_INSTANCE_FIELD(HMUI::CurvedTextMeshPro*, Label);
    DECLARE_INSTANCE_FIELD(bool, HasCustomAlignment);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_CTOR(ctor);

  public:
    void ApplyText(std::string_view text);
    void ApplyIcon(std::string_view resource);
    void ResetHighlight();

  private:
    void UpdateDefaultAlignment();
};

namespace ScoreSaber::Core::Presentation::BSML
{
    void Register();
}
