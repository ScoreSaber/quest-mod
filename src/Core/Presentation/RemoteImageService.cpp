#include "Core/Presentation/RemoteImageService.hpp"

#include "logging.hpp"

#include <System/Collections/IEnumerator.hpp>
#include <System/String.hpp>
#include <UnityEngine/Color32.hpp>
#include <UnityEngine/FilterMode.hpp>
#include <UnityEngine/HideFlags.hpp>
#include <UnityEngine/Networking/DownloadHandlerTexture.hpp>
#include <UnityEngine/Networking/UnityWebRequest.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/SpriteMeshType.hpp>
#include <UnityEngine/TextureFormat.hpp>
#include <UnityEngine/TextureWrapMode.hpp>
#include <UnityEngine/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

DEFINE_TYPE(ScoreSaber::Core::Presentation, RemoteImageService);

using namespace UnityEngine;
using namespace UnityEngine::Networking;

namespace ScoreSaber::Core::Presentation
{
    void RemoteImageService::ctor(GlobalNamespace::ICoroutineStarter* coroutineStarter)
    {
        INVOKE_CTOR();
        _coroutineStarter = coroutineStarter;
    }

    void RemoteImageService::LoadSprite(std::string url, bool circular, std::function<void(Sprite*)> onLoaded)
    {
        if (url.empty() || (!url.starts_with("http://") && !url.starts_with("https://")))
        {
            if (onLoaded)
                onLoaded(nullptr);
            return;
        }

        std::string cacheKey = circular ? "circle:" + url : url;
        auto cached = _cachedSprites.find(cacheKey);
        if (cached != _cachedSprites.end())
        {
            Sprite* sprite = cached->second.isAlive() ? cached->second.ptr() : nullptr;
            if (sprite && sprite->texture)
            {
                TouchCacheKey(cacheKey);
                if (onLoaded)
                    onLoaded(sprite);
                return;
            }

            RemoveCacheEntry(cacheKey);
            if (sprite)
            {
                _retainCounts.erase(sprite);
                DestroySprite(sprite);
            }
        }

        auto pending = _pendingLoads.find(cacheKey);
        if (pending != _pendingLoads.end())
        {
            if (onLoaded)
                pending->second.push_back(std::move(onLoaded));
            return;
        }

        if (!_coroutineStarter)
        {
            if (onLoaded)
                onLoaded(nullptr);
            return;
        }

        std::vector<std::function<void(Sprite*)>> callbacks;
        if (onLoaded)
            callbacks.push_back(std::move(onLoaded));
        _pendingLoads.emplace(cacheKey, std::move(callbacks));
        _coroutineStarter->StartCoroutine(custom_types::Helpers::CoroutineHelper::New(GetSprite(std::move(url), std::move(cacheKey), circular)));
    }

    void RemoteImageService::LoadSprite(std::string url, std::function<void(Sprite*)> onSuccess, std::function<void(std::string)> onFailure, System::Threading::CancellationToken cancellationToken)
    {
        if (cancellationToken.IsCancellationRequested)
        {
            if (onFailure)
                onFailure("Cancelled");
            return;
        }

        LoadSprite(std::move(url), false, [onSuccess = std::move(onSuccess), onFailure = std::move(onFailure), token = cancellationToken](Sprite* sprite) mutable {
            if (token.IsCancellationRequested)
            {
                if (onFailure)
                    onFailure("Cancelled");
                return;
            }
            if (sprite)
            {
                if (onSuccess)
                    onSuccess(sprite);
            }
            else if (onFailure)
            {
                onFailure("Image load failed");
            }
        });
    }

    void RemoteImageService::Retain(Sprite* sprite)
    {
        if (!sprite)
            return;
        _retainCounts[sprite]++;
    }

    void RemoteImageService::Release(Sprite* sprite)
    {
        if (!sprite)
            return;

        auto it = _retainCounts.find(sprite);
        if (it == _retainCounts.end())
            return;

        if (it->second > 1)
        {
            it->second--;
            return;
        }

        _retainCounts.erase(it);
        if (_cachedSprites.size() > MaxSpriteCacheSize)
            EvictUnusedSprites();
    }

    custom_types::Helpers::Coroutine RemoteImageService::GetSprite(std::string url, std::string cacheKey, bool circular)
    {
        auto handler = DownloadHandlerTexture::New_ctor(circular);
        auto request = UnityWebRequest::Get(StringW(url));
        request->set_downloadHandler(handler);
        request->disposeDownloadHandlerOnDispose = true;
        request->timeout = RequestTimeoutSeconds;
        co_yield reinterpret_cast<System::Collections::IEnumerator*>(request->SendWebRequest());

        Sprite* sprite = nullptr;
        bool failed = request->result == UnityWebRequest::Result::ProtocolError
            || request->result == UnityWebRequest::Result::ConnectionError
            || !System::String::IsNullOrEmpty(request->error);

        if (!failed && handler && handler->texture)
        {
            Texture2D* texture = handler->texture;
            if (circular)
            {
                Texture2D* circularTexture = CreateCircularTexture(texture);
                UnityEngine::Object::Destroy(texture);
                texture = circularTexture;
            }
            else
            {
                texture->hideFlags = HideFlags::HideAndDontSave;
            }

            if (texture)
            {
                sprite = Sprite::Create(
                    texture,
                    Rect(0.0f, 0.0f, static_cast<float>(texture->width), static_cast<float>(texture->height)),
                    Vector2(0.5f, 0.5f),
                    100.0f,
                    0,
                    SpriteMeshType::FullRect);
                sprite->hideFlags = HideFlags::HideAndDontSave;
            }
        }
        else if (failed)
        {
            INFO("Remote image failed: {} ({})", url, static_cast<std::string>(request->error ? request->error : StringW("")));
        }

        request->Dispose();

        std::vector<std::function<void(Sprite*)>> callbacks;
        auto pending = _pendingLoads.find(cacheKey);
        if (pending != _pendingLoads.end())
        {
            callbacks = std::move(pending->second);
            _pendingLoads.erase(pending);
        }

        if (sprite)
        {
            AddCacheEntry(cacheKey, sprite);
            EvictUnusedSprites();
        }

        for (auto& callback : callbacks)
        {
            try
            {
                if (callback)
                    callback(sprite);
            }
            catch (const std::exception& ex)
            {
                ERROR("Remote image callback failed: {}", ex.what());
            }
        }

        co_return;
    }

    Texture2D* RemoteImageService::CreateCircularTexture(Texture2D* source)
    {
        int width = source->width;
        int height = source->height;
        int size = std::min(width, height);
        int xOffset = (width - size) / 2;
        int yOffset = (height - size) / 2;
        ArrayW<Color32> sourcePixels = source->GetPixels32();
        ArrayW<Color32> pixels(size * size);
        float centre = (size - 1.0f) * 0.5f;
        float radius = size * 0.5f - 1.5f;
        constexpr float edgeSoftness = 1.5f;

        for (int y = 0; y < size; ++y)
        {
            int sourceRow = (y + yOffset) * width + xOffset;
            int destRow = y * size;
            for (int x = 0; x < size; ++x)
            {
                Color32 pixel = sourcePixels[sourceRow + x];
                float dx = x - centre;
                float dy = y - centre;
                float dist = std::sqrt(dx * dx + dy * dy);
                float coverage = std::clamp((radius - dist) / edgeSoftness + 0.5f, 0.0f, 1.0f);
                pixel.a = static_cast<uint8_t>(std::lround(pixel.a * coverage));
                pixels[destRow + x] = pixel;
            }
        }

        auto texture = Texture2D::New_ctor(size, size, TextureFormat::RGBA32, true, false);
        texture->name = "ScoreSaberCircle";
        texture->filterMode = FilterMode::Trilinear;
        texture->wrapMode = TextureWrapMode::Clamp;
        texture->hideFlags = HideFlags::HideAndDontSave;
        texture->SetPixels32(pixels);
        texture->Apply(true, true);
        return texture;
    }

    void RemoteImageService::AddCacheEntry(const std::string& cacheKey, Sprite* sprite)
    {
        auto existing = _cachedSprites.find(cacheKey);
        if (existing != _cachedSprites.end())
        {
            Sprite* oldSprite = existing->second.isAlive() ? existing->second.ptr() : nullptr;
            RemoveCacheEntry(cacheKey);
            if (oldSprite)
                DestroySprite(oldSprite);
        }

        _cachedSprites.emplace(cacheKey, sprite);
        _lruOrder.push_back(cacheKey);
        _lruNodes[cacheKey] = std::prev(_lruOrder.end());
    }

    void RemoteImageService::TouchCacheKey(const std::string& cacheKey)
    {
        auto it = _lruNodes.find(cacheKey);
        if (it != _lruNodes.end())
            _lruOrder.splice(_lruOrder.end(), _lruOrder, it->second);
    }

    void RemoteImageService::RemoveCacheEntry(const std::string& cacheKey)
    {
        _cachedSprites.erase(cacheKey);
        auto it = _lruNodes.find(cacheKey);
        if (it != _lruNodes.end())
        {
            _lruOrder.erase(it->second);
            _lruNodes.erase(it);
        }
    }

    void RemoteImageService::EvictUnusedSprites()
    {
        for (auto it = _lruOrder.begin(); _cachedSprites.size() > MaxSpriteCacheSize && it != _lruOrder.end();)
        {
            auto next = std::next(it);
            const std::string& key = *it;
            auto cached = _cachedSprites.find(key);
            Sprite* sprite = (cached != _cachedSprites.end() && cached->second.isAlive()) ? cached->second.ptr() : nullptr;
            if (sprite && _retainCounts.find(sprite) != _retainCounts.end())
            {
                it = next;
                continue;
            }

            RemoveCacheEntry(key);
            if (sprite)
                DestroySprite(sprite);
            it = next;
        }
    }

    void RemoteImageService::Dispose()
    {
        for (auto& [key, value] : _cachedSprites)
        {
            if (value.isAlive())
                DestroySprite(value.ptr());
        }
        _cachedSprites.clear();
        _lruOrder.clear();
        _lruNodes.clear();
        _pendingLoads.clear();
        _retainCounts.clear();
    }

    void RemoteImageService::DestroySprite(Sprite* sprite)
    {
        if (!sprite)
            return;

        Texture2D* texture = sprite->texture;
        UnityEngine::Object::Destroy(sprite);
        if (texture)
            UnityEngine::Object::Destroy(texture);
    }
}
