#include "Utils/SafePtr.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"

#include "assets.hpp"

#include <UnityEngine/Texture2D.hpp>
#include <bsml/shared/BSMLDataCache.hpp>
#include <bsml/shared/Helpers/utilities.hpp>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ScoreSaber::Core::Presentation::ScoreSaberAssets
{
    namespace
    {
        class AssetDataCacheEntry final : public BSML::DataCache::Entry
        {
          public:
            AssetDataCacheEntry(std::string key, const IncludedAsset* asset)
                : BSML::DataCache::Entry(std::move(key)), _asset(asset)
            {
            }

            ArrayW<uint8_t> get_data() const override
            {
                return _asset ? static_cast<ArrayW<uint8_t>>(*_asset) : ArrayW<uint8_t>();
            }

          private:
            const IncludedAsset* _asset;
        };

        std::vector<std::unique_ptr<AssetDataCacheEntry>> registeredEntries;
        std::unordered_map<std::string, SafePtrUnity<UnityEngine::Sprite>> spriteCache;
        bool registered = false;
    }

    void RegisterAll()
    {
        if (registered)
        {
            return;
        }
        registered = true;

        auto resources = IncludedAssets::ImageResources();
        registeredEntries.reserve(resources.size());
        for (const auto& entry : resources)
        {
            registeredEntries.push_back(std::make_unique<AssetDataCacheEntry>(std::string(entry.key), entry.asset));
        }
    }

    void OnSoftRestart()
    {
        spriteCache.clear();
    }

    UnityEngine::Sprite* LoadSprite(std::string_view resourceName)
    {
        if (resourceName.empty())
        {
            return nullptr;
        }

        std::string key(resourceName);
        if (auto it = spriteCache.find(key); it != spriteCache.end())
        {
            if (it->second)
            {
                return it->second.ptr();
            }
            spriteCache.erase(it);
        }

        const IncludedAsset* asset = IncludedAssets::FindImageResource(resourceName);
        if (!asset)
        {
            return nullptr;
        }

        auto sprite = BSML::Utilities::LoadSpriteRaw(static_cast<ArrayW<uint8_t>>(*asset));
        if (sprite)
        {
            spriteCache.emplace(std::move(key), sprite);
        }
        return sprite;
    }

    void SetImageResource(HMUI::ImageView* image, std::string_view resourceName)
    {
        if (!image)
        {
            return;
        }

        if (auto* sprite = LoadSprite(resourceName))
        {
            image->set_sprite(sprite);
            return;
        }

        if (!resourceName.empty())
        {
            BSML::Utilities::SetImage(image, StringW(resourceName));
        }
    }
}
