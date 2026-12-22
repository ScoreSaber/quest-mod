#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"

#include "logging.hpp"

#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Object.hpp>
#include <bsml/shared/BSML/Animations/AnimationStateUpdater.hpp>
#include <bsml/shared/Helpers/utilities.hpp>

#include <algorithm>
#include <cctype>

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        bool EndsWithIgnoreCase(std::string_view value, std::string_view suffix)
        {
            if (value.size() < suffix.size()) return false;
            size_t offset = value.size() - suffix.size();
            for (size_t i = 0; i < suffix.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(value[offset + i])) != std::tolower(static_cast<unsigned char>(suffix[i])))
                {
                    return false;
                }
            }
            return true;
        }

        bool IsAnimatedUrl(std::string_view url)
        {
            size_t query = url.find_first_of("?#");
            std::string_view path = query == std::string_view::npos ? url : url.substr(0, query);
            return EndsWithIgnoreCase(path, ".gif") || EndsWithIgnoreCase(path, ".apng");
        }
    }

    RemoteImageBinding::RemoteImageBinding(
        HMUI::ImageView* image,
        Core::Presentation::RemoteImageService* remoteImageService,
        UnityEngine::Sprite* fallback,
        bool circular,
        bool animated,
        std::function<void(bool)> onLoadedChanged)
        : _image(image),
          _remoteImageService(remoteImageService),
          _fallback(fallback),
          _generation(std::make_shared<uint64_t>(0)),
          _onLoadedChanged(std::move(onLoadedChanged)),
          _circular(circular),
          _animated(animated)
    {
        Clear();
    }

    RemoteImageBinding::~RemoteImageBinding()
    {
        Dispose();
    }

    void RemoteImageBinding::Load(const std::string& url)
    {
        if (_hasLoaded && _loadedUrl == url)
        {
            return;
        }

        Clear();
        _loadedUrl = url;
        _hasLoaded = true;
        if (url.empty() || !_image)
        {
            return;
        }

        uint64_t gen = ++(*_generation);
        auto genPtr = _generation;

        if (_animated && IsAnimatedUrl(url))
        {
            SafePtrUnity<HMUI::ImageView> safeImage(_image.ptr());
            auto onLoaded = _onLoadedChanged;
            BSML::Utilities::SetImage(
                _image.ptr(),
                StringW(url),
                false,
                BSML::Utilities::ScaleOptions{},
                false,
                [safeImage, genPtr, gen, onLoaded]() {
                    if (!genPtr || *genPtr != gen || !safeImage)
                    {
                        return;
                    }
                    safeImage->get_gameObject()->SetActive(true);
                    if (onLoaded) onLoaded(true);
                },
                [this, genPtr, gen, url](BSML::Utilities::ImageLoadError) {
                    if (!genPtr || *genPtr != gen)
                    {
                        return;
                    }
                    _loadedUrl.clear();
                    _hasLoaded = false;
                });
            return;
        }

        if (!_remoteImageService)
        {
            return;
        }

        SafePtrUnity<HMUI::ImageView> safeImage(_image.ptr());
        SafePtr<Core::Presentation::RemoteImageService> safeService(_remoteImageService.ptr());
        _remoteImageService->LoadSprite(url, _circular, [this, safeImage, safeService, genPtr, gen](UnityEngine::Sprite* sprite) {
            if (!genPtr || *genPtr != gen || !safeImage)
            {
                return;
            }
            if (!sprite)
            {
                _loadedUrl.clear();
                _hasLoaded = false;
                return;
            }
            if (safeService)
            {
                safeService->Retain(sprite);
            }
            _retainedSprite = sprite;
            safeImage->set_sprite(sprite);
            safeImage->get_gameObject()->SetActive(true);
            if (_onLoadedChanged)
            {
                _onLoadedChanged(true);
            }
        });
    }

    void RemoteImageBinding::Clear()
    {
        Dispose();
        if (_image)
        {
            if (_animated)
            {
                if (auto* updater = _image->GetComponent<BSML::AnimationStateUpdater*>())
                {
                    UnityEngine::Object::DestroyImmediate(updater);
                }
            }
            _image->set_sprite(_fallback ? _fallback.ptr() : nullptr);
            _image->get_gameObject()->SetActive(static_cast<bool>(_fallback));
        }
        if (_onLoadedChanged)
        {
            _onLoadedChanged(false);
        }
    }

    void RemoteImageBinding::Dispose()
    {
        if (_generation)
        {
            ++(*_generation);
        }
        _loadedUrl.clear();
        _hasLoaded = false;
        if (_retainedSprite && _remoteImageService)
        {
            _remoteImageService->Release(_retainedSprite.ptr());
        }
        _retainedSprite = nullptr;
    }
}
