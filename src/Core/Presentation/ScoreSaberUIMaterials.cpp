#include "Core/Presentation/ScoreSaberUIMaterials.hpp"

#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Color32.hpp>
#include <UnityEngine/FilterMode.hpp>
#include <UnityEngine/HideFlags.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/Resources.hpp>
#include <UnityEngine/SpriteMeshType.hpp>
#include <UnityEngine/Texture.hpp>
#include <UnityEngine/TextureFormat.hpp>
#include <UnityEngine/TextureWrapMode.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <UnityEngine/Vector2.hpp>
#include <UnityEngine/Vector4.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

DEFINE_TYPE(ScoreSaber::Core::Presentation, ScoreSaberUIMaterials);

namespace ScoreSaber::Core::Presentation
{
    namespace
    {
        constexpr std::string_view RoundedImageMaterialName = "UINoGlowRoundEdge";
        constexpr int RoundedRectTextureSize = 256;
        constexpr float RoundedRectMarginPixels = 2.0f;
        constexpr float RoundedRectCornerRadiusPixels = 48.0f;
        constexpr float RoundedRectBorderPixels = 56.0f;
        constexpr float OutlineWidthPixels = 12.0f;
        constexpr float OutlineFillAlpha = 0.18f;
    }

    void ScoreSaberUIMaterials::ctor()
    {
        INVOKE_CTOR();
    }

    float ScoreSaberUIMaterials::CapsuleRadius(float height)
    {
        return height / 2.0f * RoundedRectCornerRadiusPixels / RoundedRectBorderPixels;
    }

    UnityEngine::Material* ScoreSaberUIMaterials::RoundedImageMaterial()
    {
        if (!_roundedImageMaterial.isAlive())
        {
            auto materials = UnityEngine::Resources::FindObjectsOfTypeAll<UnityEngine::Material*>();
            for (auto material : materials)
            {
                if (material && Paper::StringConvert::from_utf16(material->name) == RoundedImageMaterialName)
                {
                    _roundedImageMaterial = material;
                    break;
                }
            }
        }

        return _roundedImageMaterial.isAlive() ? _roundedImageMaterial.ptr() : BSML::Helpers::GetUINoGlowMat();
    }

    UnityEngine::Sprite* ScoreSaberUIMaterials::BlankSprite()
    {
        if (!_blankSprite.isAlive())
        {
            _blankSprite = BSML::Utilities::ImageResources::GetBlankSprite();
        }

        return _blankSprite.ptr();
    }

    void ScoreSaberUIMaterials::ConfigureRoundedRect(HMUI::ImageView* image, float cornerRadius)
    {
        ConfigureRoundedImage(image, RoundedRectStyle::Filled, cornerRadius);
    }

    void ScoreSaberUIMaterials::ConfigureRankCard(HMUI::ImageView* image)
    {
        ConfigureRoundedImage(image, RoundedRectStyle::RankCard, DefaultCornerRadius);
    }

    void ScoreSaberUIMaterials::ConfigureOutlinedRect(HMUI::ImageView* image, float cornerRadius)
    {
        ConfigureRoundedImage(image, RoundedRectStyle::Outlined, cornerRadius);
    }

    void ScoreSaberUIMaterials::ConfigureRoundedImage(HMUI::ImageView* image, RoundedRectStyle style, float cornerRadius)
    {
        if (!image)
            return;

        auto canvases = image->GetComponentsInParent<UnityEngine::Canvas*>(true);
        UnityEngine::Canvas* rootCanvas = canvases && canvases.size() > 0 ? canvases[canvases.size() - 1] : nullptr;
        float referencePixelsPerUnit = rootCanvas ? rootCanvas->referencePixelsPerUnit : 100.0f;
        float pixelsPerUnit = RoundedRectCornerRadiusPixels * referencePixelsPerUnit / cornerRadius;
        int quantizedPixelsPerUnit = static_cast<int>(std::lround(pixelsPerUnit * 10.0f));
        auto key = std::make_pair(style, quantizedPixelsPerUnit);

        UnityEngine::Sprite* sprite = nullptr;
        auto spriteIt = _roundedSprites.find(key);
        if (spriteIt != _roundedSprites.end() && spriteIt->second.isAlive())
        {
            sprite = spriteIt->second.ptr();
        }
        else
        {
            UnityEngine::Texture2D* texture = nullptr;
            auto texIt = _roundedTextures.find(style);
            if (texIt != _roundedTextures.end() && texIt->second.isAlive())
            {
                texture = texIt->second.ptr();
            }
            else
            {
                texture = CreateRoundedRectTexture(style);
                _roundedTextures[style] = texture;
            }

            sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(RoundedRectTextureSize), static_cast<float>(RoundedRectTextureSize)),
                UnityEngine::Vector2(0.5f, 0.5f),
                pixelsPerUnit,
                0,
                UnityEngine::SpriteMeshType::FullRect,
                UnityEngine::Vector4(RoundedRectBorderPixels, RoundedRectBorderPixels, RoundedRectBorderPixels, RoundedRectBorderPixels));
            sprite->name = "ScoreSaberRoundedRect";
            sprite->hideFlags = UnityEngine::HideFlags::HideAndDontSave;
            _roundedSprites[key] = sprite;
        }

        image->overrideSprite = nullptr;
        image->sprite = sprite;
        image->material = BSML::Helpers::GetUINoGlowMat();
        image->type = UnityEngine::UI::Image::Type::Sliced;
        image->fillCenter = true;
        image->preserveAspect = false;
        image->SetAllDirty();
    }

    UnityEngine::Texture2D* ScoreSaberUIMaterials::CreateRoundedRectTexture(RoundedRectStyle style)
    {
        constexpr int size = RoundedRectTextureSize;
        constexpr float rankCardAccentWidth = 18.0f;
        float centre = (size - 1.0f) * 0.5f;
        float innerExtent = size * 0.5f - RoundedRectMarginPixels - RoundedRectCornerRadiusPixels;

        ArrayW<UnityEngine::Color32> pixels(size * size);
        for (int y = 0; y < size; ++y)
        {
            for (int x = 0; x < size; ++x)
            {
                float xDistance = std::fabs(x - centre) - innerExtent;
                float yDistance = std::fabs(y - centre) - innerExtent;
                float dx = std::max(xDistance, 0.0f);
                float dy = std::max(yDistance, 0.0f);
                float outside = std::sqrt(dx * dx + dy * dy);
                float signedDistance = outside + std::min(std::max(xDistance, yDistance), 0.0f) - RoundedRectCornerRadiusPixels;
                float shapeAlpha = std::clamp(0.5f - signedDistance, 0.0f, 1.0f);
                float layerAlpha = 1.0f;
                if (style == RoundedRectStyle::RankCard)
                {
                    layerAlpha = x <= RoundedRectMarginPixels + rankCardAccentWidth ? 0.6f : 0.05f;
                }
                else if (style == RoundedRectStyle::Outlined)
                {
                    float t = std::clamp(signedDistance + OutlineWidthPixels + 0.5f, 0.0f, 1.0f);
                    layerAlpha = OutlineFillAlpha + (1.0f - OutlineFillAlpha) * t;
                }
                uint8_t alpha = static_cast<uint8_t>(std::lround(shapeAlpha * layerAlpha * 255.0f));
                UnityEngine::Color32 color {};
                color.r = 255;
                color.g = 255;
                color.b = 255;
                color.a = alpha;
                pixels[y * size + x] = color;
            }
        }

        auto texture = UnityEngine::Texture2D::New_ctor(size, size, UnityEngine::TextureFormat::RGBA32, true, false);
        texture->name = "ScoreSaberRoundedRect";
        texture->filterMode = UnityEngine::FilterMode::Trilinear;
        texture->wrapMode = UnityEngine::TextureWrapMode::Clamp;
        texture->hideFlags = UnityEngine::HideFlags::HideAndDontSave;
        texture->SetPixels32(pixels);
        texture->Apply(true, true);
        return texture;
    }
}
