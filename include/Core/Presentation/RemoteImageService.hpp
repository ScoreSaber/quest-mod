#pragma once
#include "Utils/SafePtr.hpp"
#include <System/Object.hpp>

#include <GlobalNamespace/ICoroutineStarter.hpp>
#include <System/IDisposable.hpp>
#include <System/Threading/CancellationToken.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/Texture2D.hpp>
#include <beatsaber-hook/shared/safeptr.hpp>
#include <custom-types/shared/coroutine.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

DECLARE_CLASS_CODEGEN_INTERFACES(
        ScoreSaber::Core::Presentation,
        RemoteImageService,
        System::Object,
        System::IDisposable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::ICoroutineStarter*, _coroutineStarter);
    DECLARE_CTOR(ctor, GlobalNamespace::ICoroutineStarter* coroutineStarter);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

public:
    void LoadSprite(std::string url, bool circular, std::function<void(UnityEngine::Sprite*)> onLoaded);
    void LoadSprite(std::string url, std::function<void(UnityEngine::Sprite*)> onSuccess, std::function<void(std::string)> onFailure, System::Threading::CancellationToken cancellationToken);
    void Retain(UnityEngine::Sprite* sprite);
    void Release(UnityEngine::Sprite* sprite);

private:
    static constexpr std::size_t MaxSpriteCacheSize = 150;
    static constexpr int RequestTimeoutSeconds = 15;

    custom_types::Helpers::Coroutine GetSprite(std::string url, std::string cacheKey, bool circular);
    void AddCacheEntry(const std::string& cacheKey, UnityEngine::Sprite* sprite);
    void TouchCacheKey(const std::string& cacheKey);
    void RemoveCacheEntry(const std::string& cacheKey);
    void EvictUnusedSprites();
    static UnityEngine::Texture2D* CreateCircularTexture(UnityEngine::Texture2D* source);
    static void DestroySprite(UnityEngine::Sprite* sprite);

    std::unordered_map<std::string, SafePtrUnity<UnityEngine::Sprite>> _cachedSprites;
    std::list<std::string> _lruOrder;
    std::unordered_map<std::string, std::list<std::string>::iterator> _lruNodes;
    std::unordered_map<std::string, std::vector<std::function<void(UnityEngine::Sprite*)>>> _pendingLoads;
    std::unordered_map<UnityEngine::Sprite*, int> _retainCounts;
};
