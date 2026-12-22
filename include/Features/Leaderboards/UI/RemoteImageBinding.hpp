#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Presentation/RemoteImageService.hpp"

#include <HMUI/ImageView.hpp>
#include <UnityEngine/Sprite.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace ScoreSaber::Features::Leaderboards::UI
{
    class RemoteImageBinding
    {
      public:
        RemoteImageBinding(HMUI::ImageView* image,
                           Core::Presentation::RemoteImageService* remoteImageService,
                           UnityEngine::Sprite* fallback = nullptr,
                           bool circular = false,
                           bool animated = false,
                           std::function<void(bool)> onLoadedChanged = nullptr);
        ~RemoteImageBinding();

        RemoteImageBinding(const RemoteImageBinding&) = delete;
        RemoteImageBinding& operator=(const RemoteImageBinding&) = delete;

        void Load(const std::string& url);
        void Clear();
        void Dispose();

      private:
        SafePtrUnity<HMUI::ImageView> _image;
        SafePtr<Core::Presentation::RemoteImageService> _remoteImageService;
        SafePtrUnity<UnityEngine::Sprite> _fallback;
        SafePtrUnity<UnityEngine::Sprite> _retainedSprite;
        std::shared_ptr<uint64_t> _generation;
        std::function<void(bool)> _onLoadedChanged;
        std::string _loadedUrl;
        bool _circular = false;
        bool _animated = false;
        bool _hasLoaded = false;
    };
}
