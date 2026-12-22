#pragma once

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Players/Domain/LocalPlayerPanelState.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/CanvasGroup.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <bsml/shared/BSML/Components/ClickableText.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, PanelView, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _panelBar);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _avatarImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _countryImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _countryRankImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableText*, _playerName);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableText*, _ppText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _globalRankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _countryRankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _globalRankStack);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _countryRankStack);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _globalRankCard);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _countryRankCard);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _globalRankContent);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _countryRankContent);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _globalRankChange);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _globalRankChangeIcon);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _globalRankChangeText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _devicesRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _headsetImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _leftControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _rightControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _playerRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _placeholder);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _skeletonRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _signInCard);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _signInTitle);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _signInSubtitle);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _signInActionButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _messageRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _messageText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _promptRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _promptText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _promptLoader);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _menuButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _menuButtonContent);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::CanvasGroup*, _promptCanvasGroup);

    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardDeviceIconService*, _deviceIcons);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);

    DECLARE_INSTANCE_METHOD(void, ClickedMenu);
    DECLARE_INSTANCE_METHOD(void, ClickedProfile);
    DECLARE_INSTANCE_METHOD(void, ClickedGlobalRank);
    DECLARE_INSTANCE_METHOD(void, ClickedCountryRank);
    DECLARE_INSTANCE_METHOD(void, ClickedSignIn);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<> Ready;
    Utils::Event<> Disabled;
    Utils::Event<> MenuSelected;
    Utils::Event<> ProfileSelected;
    Utils::Event<> GlobalRankSelected;
    Utils::Event<> CountryRankSelected;
    Utils::Event<> SignInSelected;
    Utils::Event<> RetrySelected;

    static PanelView* Create(UnityEngine::Transform* parent,
                             Core::Configuration::SettingsService* settings,
                             Core::Presentation::RemoteImageService* remoteImageService,
                             Core::Presentation::ScoreSaberUIMaterials* materials,
                             LeaderboardDeviceIconService* deviceIcons,
                             Core::Presentation::UIAnimator* animator);

    UnityEngine::RectTransform* MenuButton() const { return _menuButton ? _menuButton->get_rectTransform() : nullptr; }
    void ApplyState(const Data::LocalPlayerPanelState& state, bool showSignIn = false, bool showRetry = false, std::string_view retryMessage = "");
    void SetPromptInfo(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter = std::nullopt);
    void SetPromptError(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter = std::nullopt);
    void SetPromptSuccess(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter = std::nullopt);

  private:
    enum class PromptState { Hidden, Message, Loading };

    void Parsed();
    void ConfigureRankCard(BSML::ClickableImage* card, UnityEngine::RectTransform* content);
    void ConfigureMenuButton();
    void AddHeaderGradientBackground();
    void ApplyGlobalRankChange(int rankChange);
    void ClearPlayer();
    void AnimatePlayer(const Data::Player& player);
    void SetPrompt(const std::string& status, bool showLoadingIndicator, std::optional<float> dismissAfter);
    void DismissPrompt(float delay = 0.0f);
    void SetPromptState(PromptState state);
    void PlacePrompt(float visibility);
    void KillPromptTweens();
    void DisposeImageBindings();
    std::string FormatRank(int rank) const;
    static void DisableChildRaycasts(UnityEngine::RectTransform* root);

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::unique_ptr<RemoteImageBinding> _avatarBinding;
    std::unique_ptr<RemoteImageBinding> _countryBinding;
    std::unique_ptr<RemoteImageBinding> _countryRankBinding;
    Data::LocalPlayerPanelState _state = Data::LocalPlayerPanelState::Initial();
    double _shownPP = 0.0;
    std::string _shownPlayerId;
    PromptState _prompt = PromptState::Hidden;
    bool _isRetryAction = false;
    bool _showSignIn = false;
    bool _showRetry = false;
    std::string _retryMessage;
};
