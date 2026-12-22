#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/PanelView.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <HMUI/Touchable.hpp>
#include <UnityEngine/AdditionalCanvasShaderChannels.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Color32.hpp>
#include <UnityEngine/FilterMode.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/HideFlags.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/SpriteMeshType.hpp>
#include <UnityEngine/Texture2D.hpp>
#include <UnityEngine/TextureFormat.hpp>
#include <UnityEngine/TextureWrapMode.hpp>
#include <UnityEngine/UI/Graphic.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/Vector3.hpp>
#include <VRUIControls/VRGraphicRaycaster.hpp>
#include <Zenject/DiContainer.hpp>
#include <bsml/shared/BSML.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, PanelView);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        constexpr float PromptHiddenY = 7.6f;
        constexpr float PromptVisibleY = 11.2f;
        constexpr const char* PromptShow = "prompt-show";
        constexpr const char* PromptDismiss = "prompt-dismiss";

        const UnityEngine::Color HeaderFillLeft{0.07f, 0.205f, 0.36f, 0.66f};
        const UnityEngine::Color HeaderFillRight{0.05f, 0.10f, 0.18f, 0.64f};
        const UnityEngine::Color HeaderBorderLeft{0.48f, 0.76f, 0.96f, 0.44f};
        const UnityEngine::Color HeaderBorderRight{0.72f, 0.88f, 0.98f, 0.38f};
        const UnityEngine::Color MenuButtonIdle{0.74f, 0.86f, 1.0f, 0.56f};

        SafePtrUnity<UnityEngine::Sprite> headerRibbonSprite;
        SafePtrUnity<UnityEngine::Sprite> menuButtonSprite;

        float Clamp01(float value)
        {
            return std::clamp(value, 0.0f, 1.0f);
        }

        float SmoothStep(float from, float to, float t)
        {
            float x = Clamp01((t - from) / (to - from));
            return x * x * (3.0f - 2.0f * x);
        }

        float Lerp(float a, float b, float t)
        {
            return a + (b - a) * Clamp01(t);
        }

        uint8_t ToByte(float value)
        {
            return static_cast<uint8_t>(std::lround(Clamp01(value) * 255.0f));
        }

        UnityEngine::Color32 MakeColor32(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
        {
            UnityEngine::Color32 color{};
            color.r = r;
            color.g = g;
            color.b = b;
            color.a = a;
            return color;
        }

        UnityEngine::Sprite* GetMenuButtonSprite()
        {
            if (menuButtonSprite)
            {
                return menuButtonSprite.ptr();
            }

            constexpr int size = 128;
            constexpr float margin = 2.0f;
            constexpr float cornerRadius = 20.0f;
            constexpr float borderWidth = 2.2f;
            constexpr float centre = (size - 1.0f) * 0.5f;
            constexpr float halfSize = size * 0.5f;
            constexpr float innerExtent = halfSize - margin - cornerRadius;
            ArrayW<UnityEngine::Color32> pixels(size * size);

            for (int y = 0; y < size; ++y)
            {
                float ny = (static_cast<float>(y) - centre) / halfSize;
                for (int x = 0; x < size; ++x)
                {
                    float nx = (static_cast<float>(x) - centre) / halfSize;
                    float xDistance = std::abs(static_cast<float>(x) - centre) - innerExtent;
                    float yDistance = std::abs(static_cast<float>(y) - centre) - innerExtent;
                    float ox = std::max(xDistance, 0.0f);
                    float oy = std::max(yDistance, 0.0f);
                    float outside = std::sqrt(ox * ox + oy * oy);
                    float signedDistance = outside + std::min(std::max(xDistance, yDistance), 0.0f) - cornerRadius;
                    float shapeAlpha = Clamp01(0.5f - signedDistance);
                    float edgeFactor = Clamp01(signedDistance + borderWidth + 0.5f);

                    float diag = (-nx + ny) * 0.70710678f;
                    float topLeft = std::pow(Clamp01(diag * 0.85f), 1.6f);
                    float bottomRight = std::pow(Clamp01(-diag * 0.85f), 1.8f);
                    float rimLight = Clamp01(topLeft * 0.90f + bottomRight * 0.65f);
                    float borderFade = Lerp(0.14f, 0.44f, rimLight);
                    constexpr float fillFade = 0.12f;

                    float alpha = shapeAlpha * Lerp(fillFade, borderFade, edgeFactor);
                    pixels[y * size + x] = MakeColor32(255, 255, 255, ToByte(alpha));
                }
            }

            auto* texture = UnityEngine::Texture2D::New_ctor(size, size, UnityEngine::TextureFormat::RGBA32, true, false);
            texture->set_name("ScoreSaberHeaderMenuButton");
            texture->set_filterMode(UnityEngine::FilterMode::Trilinear);
            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_hideFlags(UnityEngine::HideFlags::HideAndDontSave);
            texture->SetPixels32(pixels);
            texture->Apply(true, true);

            auto sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(size), static_cast<float>(size)),
                UnityEngine::Vector2(0.5f, 0.5f),
                100.0f,
                0,
                UnityEngine::SpriteMeshType::FullRect);
            sprite->set_name("ScoreSaberHeaderMenuButton");
            sprite->set_hideFlags(UnityEngine::HideFlags::HideAndDontSave);
            menuButtonSprite = sprite;
            return sprite.ptr();
        }

        UnityEngine::Sprite* GetHeaderRibbonSprite()
        {
            if (headerRibbonSprite)
            {
                return headerRibbonSprite.ptr();
            }

            constexpr int width = 1024;
            constexpr int height = 192;
            constexpr float widthUnits = 92.1f;
            constexpr float heightUnits = 16.1f;
            constexpr float edgeMargin = 0.22f;
            constexpr float cornerRadius = 2.6f;
            constexpr float borderThickness = 0.13f;
            constexpr float aaWidth = 0.11f;
            constexpr float leftEdge = edgeMargin;
            constexpr float centerY = heightUnits * 0.5f;
            constexpr float halfHeight = centerY - edgeMargin;
            constexpr float halfInnerY = halfHeight - cornerRadius;
            ArrayW<UnityEngine::Color32> pixels(width * height);

            for (int x = 0; x < width; ++x)
            {
                float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
                float ux = u * widthUnits;
                float topFade = std::pow(1.0f - SmoothStep(0.0f, 1.0f, Clamp01((u - 0.58f) / 0.42f)), 1.15f);
                float bottomBorderFade = std::pow(1.0f - SmoothStep(0.0f, 1.0f, Clamp01((u - 0.08f) / 0.32f)), 1.25f);
                float bottomFillFade = std::pow(1.0f - SmoothStep(0.0f, 1.0f, Clamp01((u - 0.48f) / 0.50f)), 1.15f);

                float tint = SmoothStep(0.0f, 1.0f, Clamp01((u - 0.32f) / 0.56f));
                UnityEngine::Color fillColor = UnityEngine::Color::Lerp(HeaderFillLeft, HeaderFillRight, tint);
                UnityEngine::Color borderColor = UnityEngine::Color::Lerp(HeaderBorderLeft, HeaderBorderRight, tint);

                float topArg = (u - 0.14f) / 0.17f;
                float topGlow = std::exp(-(topArg * topArg));
                float bottomArg = (u - 0.06f) / 0.11f;
                float bottomGlow = std::exp(-(bottomArg * bottomArg));

                float dx = (leftEdge + cornerRadius) - ux;
                for (int y = 0; y < height; ++y)
                {
                    float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
                    float uy = v * heightUnits;
                    float absY = std::abs(uy - centerY);
                    float dy = absY - halfInnerY;

                    float signedDist = dx > 0.0f && dy > 0.0f
                        ? std::sqrt(dx * dx + dy * dy) - cornerRadius
                        : std::max(leftEdge - ux, absY - halfHeight);
                    float shapeMask = Clamp01(0.5f - signedDist / aaWidth);
                    float borderMask = shapeMask * Clamp01(1.0f - (-signedDist - borderThickness) / aaWidth);

                    float topWeight = SmoothStep(0.30f, 0.85f, v);
                    float bottomWeight = 1.0f - SmoothStep(0.15f, 0.65f, v);
                    float sideArg = (v - 0.46f) / 0.24f;
                    float sideDip = 1.0f - 0.48f * std::exp(-(sideArg * sideArg));
                    float borderLight = Lerp(0.32f, 1.0f, Clamp01(topWeight * (0.42f + 0.58f * topGlow) + bottomWeight * (0.34f + 0.42f * bottomGlow))) * sideDip;

                    float borderHorizontalFade = Lerp(bottomBorderFade, topFade, SmoothStep(0.25f, 0.75f, v));
                    float fillHorizontalFade = Lerp(bottomFillFade, topFade, SmoothStep(0.0f, 1.0f, v));

                    float fillAlpha = fillColor.a * shapeMask * fillHorizontalFade;
                    float borderAlpha = borderColor.a * borderMask * borderHorizontalFade * borderLight;
                    float outAlpha = borderAlpha + fillAlpha * (1.0f - borderAlpha);

                    if (outAlpha <= 0.0005f)
                    {
                        pixels[y * width + x] = MakeColor32(0, 0, 0, 0);
                        continue;
                    }

                    float fillWeight = fillAlpha * (1.0f - borderAlpha);
                    float r = (borderColor.r * borderAlpha + fillColor.r * fillWeight) / outAlpha;
                    float g = (borderColor.g * borderAlpha + fillColor.g * fillWeight) / outAlpha;
                    float b = (borderColor.b * borderAlpha + fillColor.b * fillWeight) / outAlpha;
                    pixels[y * width + x] = MakeColor32(ToByte(r), ToByte(g), ToByte(b), ToByte(outAlpha));
                }
            }

            auto* texture = UnityEngine::Texture2D::New_ctor(width, height, UnityEngine::TextureFormat::RGBA32, true, false);
            texture->set_name("ScoreSaberHeaderRibbon");
            texture->set_filterMode(UnityEngine::FilterMode::Trilinear);
            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_hideFlags(UnityEngine::HideFlags::HideAndDontSave);
            texture->SetPixels32(pixels);
            texture->Apply(true, true);

            auto sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)),
                UnityEngine::Vector2(0.5f, 0.5f),
                100.0f,
                0,
                UnityEngine::SpriteMeshType::FullRect);
            sprite->set_name("ScoreSaberHeaderRibbon");
            sprite->set_hideFlags(UnityEngine::HideFlags::HideAndDontSave);
            headerRibbonSprite = sprite;
            return sprite.ptr();
        }
    }

    void PanelView::ctor()
    {
        INVOKE_CTOR();
    }

    PanelView* PanelView::Create(
        UnityEngine::Transform* parent,
        Core::Configuration::SettingsService* settings,
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        LeaderboardDeviceIconService* deviceIcons,
        Core::Presentation::UIAnimator* animator)
    {
        auto* go = UnityEngine::GameObject::New_ctor("ScoreSaberPanelView");
        go->set_layer(5);
        auto* rect = go->AddComponent<UnityEngine::RectTransform*>();
        if (parent)
        {
            rect->SetParent(parent, false);
        }
        rect->set_anchorMin({0.5f, 1.0f});
        rect->set_anchorMax({0.5f, 1.0f});
        rect->set_pivot({0.5f, 0.5f});
        rect->set_anchoredPosition({0.0f, 16.0f});
        rect->set_sizeDelta({96.0f, 20.0f});

        auto* canvas = go->AddComponent<UnityEngine::Canvas*>();
        canvas->set_additionalShaderChannels(static_cast<UnityEngine::AdditionalCanvasShaderChannels>(
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::TexCoord1) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::TexCoord2) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::Normal) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::Tangent)));
        VRUIControls::VRGraphicRaycaster* raycaster = nullptr;
        if (auto* container = BSML::Helpers::GetDiContainer())
        {
            raycaster = container->InstantiateComponent<VRUIControls::VRGraphicRaycaster*>(go);
        }
        if (!raycaster)
        {
            raycaster = go->AddComponent<VRUIControls::VRGraphicRaycaster*>();
        }
        if (raycaster && !raycaster->_physicsRaycaster && parent)
        {
            if (auto* parentRaycaster = parent->GetComponentInParent<VRUIControls::VRGraphicRaycaster*>())
            {
                raycaster->_physicsRaycaster = parentRaycaster->_physicsRaycaster;
            }
        }

        auto* view = go->AddComponent<PanelView*>();
        view->_settings = settings;
        view->_remoteImageService = remoteImageService;
        view->_materials = materials;
        view->_deviceIcons = deviceIcons;
        view->_animator = animator;
        view->_parser = BSML::parse_and_construct(IncludedAssets::PanelView_bsml, go->get_transform(), view);
        view->Parsed();
        return view;
    }

    void PanelView::Parsed()
    {
        DisposeImageBindings();
        if (auto* touchable = GetComponent<HMUI::Touchable*>())
        {
            touchable->set_raycastTarget(false);
        }

        ConfigureRankCard(_globalRankCard, _globalRankContent);
        ConfigureRankCard(_countryRankCard, _countryRankContent);
        ConfigureMenuButton();

        auto* blankSprite = BSML::Utilities::ImageResources::GetBlankSprite();
        _avatarBinding = std::make_unique<RemoteImageBinding>(_avatarImage, _remoteImageService, blankSprite, true);
        _countryBinding = std::make_unique<RemoteImageBinding>(_countryImage, _remoteImageService, blankSprite);
        _countryRankBinding = std::make_unique<RemoteImageBinding>(_countryRankImage, _remoteImageService, blankSprite);

        if (_promptRoot)
        {
            _promptCanvasGroup = _promptRoot->GetComponent<UnityEngine::CanvasGroup*>();
            if (!_promptCanvasGroup) _promptCanvasGroup = _promptRoot->get_gameObject()->AddComponent<UnityEngine::CanvasGroup*>();
            _promptRoot->get_gameObject()->SetActive(false);
        }

        AddHeaderGradientBackground();
        ApplyState(_state, _showSignIn, _showRetry, _retryMessage);
        Ready.Invoke();
    }

    void PanelView::ConfigureRankCard(BSML::ClickableImage* card, UnityEngine::RectTransform* content)
    {
        if (card)
        {
            auto* layout = card->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (!layout) layout = card->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
            layout->set_ignoreLayout(true);
            UIElements::Stretch(card->get_rectTransform());
            card->get_transform()->SetAsFirstSibling();
        }

        DisableChildRaycasts(content);
    }

    void PanelView::ConfigureMenuButton()
    {
        if (_menuButton)
        {
            _menuButton->set_sprite(GetMenuButtonSprite());
            _menuButton->set_material(BSML::Helpers::GetUINoGlowMat());
            _menuButton->set_type(UnityEngine::UI::Image::Type::Simple);
            _menuButton->set_preserveAspect(false);
            _menuButton->set_defaultColor(MenuButtonIdle);
            _menuButton->set_highlightColor(LeaderboardStyle::Primary);
            _menuButton->set_color(MenuButtonIdle);
            UIElements::Skew(_menuButton);
            _menuButton->SetAllDirty();
        }

        DisableChildRaycasts(_menuButtonContent);
    }

    void PanelView::AddHeaderGradientBackground()
    {
        if (!_panelBar) return;

        auto* ribbon = UIElements::CreateImage(_panelBar, "HeaderGradientRibbon", {0.0f, 0.0f}, {0.0f, 0.0f});
        auto rect = ribbon->get_rectTransform();
        rect->set_anchorMin({0.0f, 0.0f});
        rect->set_anchorMax({1.0f, 1.0f});
        rect->set_offsetMin({-2.4f, -0.55f});
        rect->set_offsetMax({4.2f, 0.55f});
        ribbon->get_transform()->SetAsFirstSibling();
        ribbon->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>()->set_ignoreLayout(true);
        ribbon->set_sprite(GetHeaderRibbonSprite());
        ribbon->set_type(UnityEngine::UI::Image::Type::Simple);
        ribbon->set_preserveAspect(false);
        ribbon->set_color(UnityEngine::Color::get_white());
        UIElements::Skew(ribbon);
        ribbon->SetAllDirty();
    }

    void PanelView::ApplyGlobalRankChange(int rankChange)
    {
        if (!_globalRankChange) return;

        bool visible = _settings && _settings->ShowLocalPlayerRank() && rankChange != 0;
        _globalRankChange->get_gameObject()->SetActive(visible);
        if (!visible) return;

        auto color = rankChange > 0 ? LeaderboardStyle::PositiveText : LeaderboardStyle::Negative;
        if (_globalRankChangeIcon)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(
                _globalRankChangeIcon,
                rankChange > 0 ? "ScoreSaber.Resources.icons.caret-up.png" : "ScoreSaber.Resources.icons.caret-down.png");
            _globalRankChangeIcon->set_color(color);
        }
        if (_globalRankChangeText)
        {
            _globalRankChangeText->set_color(color);
            _globalRankChangeText->set_text(StringW(LeaderboardFormatting::Number(std::abs(rankChange))));
        }
    }

    void PanelView::ApplyState(const Data::LocalPlayerPanelState& state, bool showSignIn, bool showRetry, std::string_view retryMessage)
    {
        using Data::Private::LeaderboardElement;
        _state = state;
        _showSignIn = showSignIn;
        _showRetry = showRetry;
        _retryMessage = std::string(retryMessage);
        _isRetryAction = showRetry;

        bool hasPlayer = state.player.has_value();
        bool hasActionCard = !hasPlayer && (showSignIn || showRetry);
        bool hasMessage = !hasPlayer && !hasActionCard && !state.globalRankingText.empty();
        bool showSkeleton = !hasPlayer && !hasActionCard && !hasMessage;

        if (_playerRoot) _playerRoot->get_gameObject()->SetActive(hasPlayer);
        if (_placeholder) _placeholder->get_gameObject()->SetActive(!hasPlayer);
        if (_skeletonRoot) _skeletonRoot->get_gameObject()->SetActive(showSkeleton);
        if (_signInCard) _signInCard->get_gameObject()->SetActive(hasActionCard);
        if (_messageRoot) _messageRoot->get_gameObject()->SetActive(hasMessage);

        if (hasActionCard)
        {
            if (showRetry)
            {
                if (_signInTitle) _signInTitle->set_text("Connection issue");
                if (_signInSubtitle) _signInSubtitle->set_text(StringW(_retryMessage.empty() ? "Could not reach ScoreSaber" : _retryMessage));
                if (_signInActionButton) _signInActionButton->ApplyText("Retry");
            }
            else
            {
                if (_signInTitle) _signInTitle->set_text("Sign in to ScoreSaber");
                if (_signInSubtitle) _signInSubtitle->set_text("Submit scores, earn PP and track ranks");
                if (_signInActionButton) _signInActionButton->ApplyText("Sign In");
            }
        }

        if (hasMessage && _messageText)
        {
            _messageText->set_text(StringW(state.globalRankingText));
        }

        if (!_avatarBinding)
        {
            return;
        }

        if (!hasPlayer)
        {
            ClearPlayer();
            if (_animator && _placeholder && (!_shownPlayerId.empty() || _placeholder->get_gameObject()->get_activeInHierarchy()))
            {
                _animator->Settle(_placeholder);
            }
            _shownPlayerId.clear();
            return;
        }

        const auto& player = *state.player;
        AnimatePlayer(player);

        if (_playerName)
        {
            _playerName->set_text(StringW(Paper::StringConvert::from_utf16(player.name)));
            _playerName->set_defaultColor(LeaderboardStyle::PlayerName(player));
        }

        bool showRanks = !_settings || _settings->Shows(LeaderboardElement::ProfileRanks);
        if (_globalRankStack) _globalRankStack->get_gameObject()->SetActive(showRanks);
        if (_countryRankStack) _countryRankStack->get_gameObject()->SetActive(showRanks);
        if (_globalRankText) _globalRankText->set_text(StringW(FormatRank(player.rank)));
        if (_countryRankText) _countryRankText->set_text(StringW(FormatRank(player.countryRank)));

        _avatarBinding->Load(player.profilePicture);
        std::string flagUrl = Core::Api::ScoreSaberUrls::Flag(player.country);
        if (_countryBinding) _countryBinding->Load(flagUrl);
        if (_countryRankBinding) _countryRankBinding->Load(flagUrl);

        int rankChange = player.scoreStats.has_value() ? player.scoreStats->rankChange : 0;
        ApplyGlobalRankChange(rankChange);

        bool showDevices = !_settings || _settings->Shows(LeaderboardElement::ProfileDevices);
        if (_devicesRoot) _devicesRoot->get_gameObject()->SetActive(showDevices);
        if (showDevices && _deviceIcons && player.scoreStats.has_value())
        {
            const auto& stats = *player.scoreStats;
            _deviceIcons->ShowHeadset(_headsetImage, stats.deviceHmd);
            _deviceIcons->ShowController(_leftControllerImage, stats.deviceControllerLeft, stats.deviceHmd, true);
            _deviceIcons->ShowController(_rightControllerImage, stats.deviceControllerRight, stats.deviceHmd, false);
        }
        else if (_deviceIcons)
        {
            _deviceIcons->ShowHeadset(_headsetImage, std::nullopt);
            _deviceIcons->ShowController(_leftControllerImage, std::nullopt, std::nullopt, true);
            _deviceIcons->ShowController(_rightControllerImage, std::nullopt, std::nullopt, false);
        }
    }

    void PanelView::ClearPlayer()
    {
        if (_avatarBinding) _avatarBinding->Clear();
        if (_countryBinding) _countryBinding->Clear();
        if (_countryRankBinding) _countryRankBinding->Clear();
    }

    void PanelView::AnimatePlayer(const Data::Player& player)
    {
        double target = player.pp;
        bool signedIn = _shownPlayerId != player.id;
        _shownPlayerId = player.id;
        if (signedIn && _animator)
        {
            if (_playerRoot) _animator->Settle(_playerRoot);
            if (_avatarImage) _animator->Pop(_avatarImage->get_transform().ptr(), 0.85f, Core::Presentation::UIAnimator::Slow);
            _shownPP = 0.0;
        }

        if (std::abs(_shownPP - target) < 0.001)
        {
            if (_ppText) _ppText->set_text(StringW(LeaderboardFormatting::PPPill(target)));
            return;
        }

        if (_animator && _playerRoot)
        {
            SafePtrUnity<PanelView> self(this);
            _animator->Count(_playerRoot, "pp", _shownPP, target, [self](double value) {
                if (!self) return;
                self->_shownPP = value;
                if (self->_ppText) self->_ppText->set_text(StringW(LeaderboardFormatting::PPPill(value)));
            }, signedIn ? 0.9f : Core::Presentation::UIAnimator::Slow, signedIn ? 0.12f : 0.0f);
        }
        else
        {
            _shownPP = target;
            if (_ppText) _ppText->set_text(StringW(LeaderboardFormatting::PPPill(target)));
        }
    }

    std::string PanelView::FormatRank(int rank) const
    {
        if (rank <= 0) return "";
        return _settings && _settings->ShowLocalPlayerRank() ? "#" + LeaderboardFormatting::Number(rank) : "Hidden";
    }

    void PanelView::SetPromptInfo(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter)
    {
        SetPrompt(status, showLoadingIndicator, dismissAfter);
    }

    void PanelView::SetPromptError(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter)
    {
        SetPrompt("<color=#fc8181>" + status + "</color>", showLoadingIndicator, dismissAfter);
    }

    void PanelView::SetPromptSuccess(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter)
    {
        SetPrompt("<color=#89fc81>" + status + "</color>", showLoadingIndicator, dismissAfter);
    }

    void PanelView::SetPrompt(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter)
    {
        if (!_promptRoot) return;
        bool wasShown = _prompt != PromptState::Hidden;
        KillPromptTweens();
        if (_promptText) _promptText->set_text(StringW(status));
        SetPromptState(showLoadingIndicator ? PromptState::Loading : PromptState::Message);
        if (wasShown || !_animator)
        {
            PlacePrompt(1.0f);
        }
        else
        {
            SafePtrUnity<PanelView> self(this);
            _animator->Tween(_promptRoot, PromptShow, 0.0f, 1.0f, 0.4f, [self](float v) {
                if (self) self->PlacePrompt(v);
            }, GlobalNamespace::EaseType::OutBack);
        }

        if (dismissAfter.has_value())
        {
            DismissPrompt(*dismissAfter);
        }
    }

    void PanelView::DismissPrompt(float delay)
    {
        if (_prompt == PromptState::Hidden || !_promptRoot) return;
        bool immediate = delay <= 0.0f;
        float from = 1.0f;
        if (immediate && _animator)
        {
            _animator->Kill(_promptRoot, PromptShow);
            from = _promptCanvasGroup ? _promptCanvasGroup->get_alpha() : 1.0f;
        }
        if (_animator)
        {
            SafePtrUnity<PanelView> self(this);
            _animator->Tween(_promptRoot, PromptDismiss, from, 0.0f, 0.5f, [self](float v) {
                if (self) self->PlacePrompt(v);
            }, GlobalNamespace::EaseType::InOutCubic, delay, [self]() {
                if (self) self->SetPromptState(PromptState::Hidden);
            }, immediate);
        }
        else
        {
            SetPromptState(PromptState::Hidden);
        }
    }

    void PanelView::SetPromptState(PromptState state)
    {
        _prompt = state;
        if (_promptRoot) _promptRoot->get_gameObject()->SetActive(state != PromptState::Hidden);
        if (_promptLoader) _promptLoader->get_gameObject()->SetActive(state == PromptState::Loading);
    }

    void PanelView::PlacePrompt(float visibility)
    {
        if (_promptRoot)
        {
            auto pos = _promptRoot->get_localPosition();
            pos.y = PromptHiddenY + (PromptVisibleY - PromptHiddenY) * visibility;
            _promptRoot->set_localPosition(pos);
        }
        if (_promptCanvasGroup)
        {
            _promptCanvasGroup->set_alpha(std::clamp(visibility, 0.0f, 1.0f));
        }
    }

    void PanelView::KillPromptTweens()
    {
        if (_animator && _promptRoot)
        {
            _animator->Kill(_promptRoot, PromptShow);
            _animator->Kill(_promptRoot, PromptDismiss);
        }
    }

    void PanelView::ClickedMenu() { MenuSelected.Invoke(); }
    void PanelView::ClickedProfile() { ProfileSelected.Invoke(); }
    void PanelView::ClickedGlobalRank() { GlobalRankSelected.Invoke(); }
    void PanelView::ClickedCountryRank() { CountryRankSelected.Invoke(); }

    void PanelView::ClickedSignIn()
    {
        if (_isRetryAction)
        {
            RetrySelected.Invoke();
        }
        else
        {
            SignInSelected.Invoke();
        }
    }

    void PanelView::DisableChildRaycasts(UnityEngine::RectTransform* root)
    {
        if (!root) return;
        for (auto g : root->GetComponentsInChildren<UnityEngine::UI::Graphic*>(true))
        {
            if (g) g->set_raycastTarget(false);
        }
    }

    void PanelView::OnDisable()
    {
        KillPromptTweens();
        if (_prompt != PromptState::Hidden)
        {
            SetPromptState(PromptState::Hidden);
        }
        Disabled.Invoke();
    }

    void PanelView::OnDestroy()
    {
        KillPromptTweens();
        DisposeImageBindings();
    }

    void PanelView::DisposeImageBindings()
    {
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_countryBinding) _countryBinding->Dispose();
        if (_countryRankBinding) _countryRankBinding->Dispose();
    }
}
