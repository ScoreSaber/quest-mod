#pragma once
#include "Utils/SafePtr.hpp"
#include <System/Object.hpp>

#include <HMUI/ImageView.hpp>
#include <System/zzzz__Object_def.hpp>
#include <UnityEngine/Material.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/Texture2D.hpp>
#include <beatsaber-hook/shared/safeptr.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <map>
#include <string_view>
#include <utility>

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Presentation, ScoreSaberUIMaterials, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    static constexpr float DefaultCornerRadius = 0.9f;

    static float CapsuleRadius(float height);

    UnityEngine::Material* RoundedImageMaterial();
    UnityEngine::Sprite* BlankSprite();
    void ConfigureRoundedRect(HMUI::ImageView* image, float cornerRadius = DefaultCornerRadius);
    void ConfigureRankCard(HMUI::ImageView* image);
    void ConfigureOutlinedRect(HMUI::ImageView* image, float cornerRadius = DefaultCornerRadius);

  private:
    enum class RoundedRectStyle
    {
        Filled,
        RankCard,
        Outlined,
    };

    void ConfigureRoundedImage(HMUI::ImageView* image, RoundedRectStyle style, float cornerRadius);
    static UnityEngine::Texture2D* CreateRoundedRectTexture(RoundedRectStyle style);

    SafePtrUnity<UnityEngine::Material> _roundedImageMaterial;
    SafePtrUnity<UnityEngine::Sprite> _blankSprite;
    std::map<RoundedRectStyle, SafePtrUnity<UnityEngine::Texture2D>> _roundedTextures;
    std::map<std::pair<RoundedRectStyle, int>, SafePtrUnity<UnityEngine::Sprite>> _roundedSprites;
};
