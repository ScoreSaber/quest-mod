#include "Utils/SafePtr.hpp"
#include "Features/Live/Ludus/UI/LiveChatFloatingViewController.hpp"

#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/AsyncUtils.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/Camera.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/Vector3.hpp>
#include <UnityEngine/WaitForSeconds.hpp>
#include <bsml/shared/BSML-Lite.hpp>
#include <bsml/shared/BSML.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <limits>

DEFINE_TYPE(ScoreSaber::Features::Live::Ludus::UI, LiveChatFloatingViewController);

namespace ScoreSaber::Features::Live::Ludus::UI
{
    using namespace ScoreSaber::Core::Presentation;
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr int ScrollStep = 2;
        constexpr float ContentWidth = 98.4f;
        constexpr float RowGap = 1.0f;
        constexpr float RowTextPadLeft = 2.4f;
        constexpr float RowTextPadRight = 2.4f;
        constexpr float MessageTextWidth = ContentWidth - RowTextPadLeft - RowTextPadRight;
        constexpr float RowTextPadY = 1.2f;
        constexpr float RowMinHeight = 6.0f;
        constexpr float MessageBaseFontSize = 2.65f;
        constexpr float LogBaseFontSize = 2.3f;
        constexpr float TextLineSpacing = 2.0f;
        constexpr float FeedTopY = 29.8f;
        constexpr float FeedBottomMenuY = -30.2f;
        constexpr float FeedBottomGameplayY = -38.2f;
        constexpr float KeyboardDistance = 0.92f;
        constexpr float KeyboardVerticalOffset = -0.26f;
        constexpr float KeyboardWidth = 74.0f;
        constexpr float KeyboardHeight = 40.0f;
        constexpr float KeyboardContentScale = 0.66f;
        constexpr float KeyboardDismissWidth = 180.0f;
        constexpr float KeyboardDismissHeight = 110.0f;
        constexpr float StatusAutoClearSeconds = 3.2f;
        constexpr const char* DefaultStatus = "Spectator chat";
        constexpr const char* KeyboardMarkup =
            "<modal-keyboard id='_chatKeyboard' show-event='open-chat-keyboard' hide-event='hide-chat-keyboard' click-off-closes='true' move-to-center='false' value='chatDraft' on-enter='ChatEntered' clear-on-open='false' />";
        constexpr const char* GlyphWarmupText = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 :.-_!?/[]()";
        constexpr const char* TimeColorHex = "#848FA4";
        constexpr const char* LogNameColorHex = "#9BA5B8";
        constexpr const char* LinkTagHex = "#38BDF8";

        UnityEngine::Color CardFillMenu() { return LeaderboardStyle::WithAlpha(LeaderboardStyle::Card, 0.88f); }
        UnityEngine::Color CardFillGameplay() { return LeaderboardStyle::WithAlpha(LeaderboardStyle::Card, 0.62f); }
        constexpr UnityEngine::Color ChatRowFill {0.095f, 0.11f, 0.155f, 0.78f};
        constexpr UnityEngine::Color SelfRowFill {0.145f, 0.13f, 0.08f, 0.78f};
        constexpr UnityEngine::Color LinkRowFill {0.075f, 0.145f, 0.21f, 0.84f};
        constexpr UnityEngine::Color LinkRowHoverFill {0.11f, 0.22f, 0.32f, 0.94f};
        constexpr UnityEngine::Color LogRowFill {0.07f, 0.08f, 0.115f, 0.56f};
        constexpr UnityEngine::Color ConnectedDotColor {0.133f, 0.773f, 0.369f, 1.0f};
        constexpr UnityEngine::Color ToastBackground {0.075f, 0.09f, 0.135f, 0.96f};

        std::string Trim(std::string_view value)
        {
            size_t start = 0;
            size_t end = value.size();
            while (start < end && std::isspace(static_cast<unsigned char>(value[start]))) ++start;
            while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
            return std::string(value.substr(start, end - start));
        }

        std::string EscapeRichText(std::string_view value)
        {
            std::string out;
            out.reserve(value.size());
            for (char c : value)
            {
                if (c == '<')
                {
                    out += "<\xE2\x81\xA0";
                }
                else
                {
                    out.push_back(c);
                }
            }
            return out;
        }

        std::string Truncate(const std::string& value, size_t maxLength)
        {
            if (value.size() <= maxLength)
            {
                return value;
            }
            return value.substr(0, maxLength - 3) + "...";
        }

        void SetIconButtonEnabled(HMUI::ImageView* button, HMUI::ImageView* icon, bool enabled)
        {
            if (!button || !icon)
            {
                return;
            }
            button->set_raycastTarget(enabled);
            button->set_color(enabled ? LeaderboardStyle::Control : LeaderboardStyle::WithAlpha(LeaderboardStyle::Control, 0.35f));
            icon->set_color(enabled ? LeaderboardStyle::Foreground : LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.3f));
        }

        LiveChatRowModel BuildRowModel(
            const Domain::LiveChatEntry& entry,
            std::optional<Services::LiveChatLinkTarget> linkTarget,
            const std::string& formattedSenderName,
            const std::string& text,
            const std::string& localPlayerId)
        {
            LiveChatRowModel model;
            model.key = entry.Key();
            model.isChat = entry.IsChat();
            model.isSelf = entry.IsChat() && !localPlayerId.empty() && entry.senderPlayerId == localPlayerId;
            model.linkTarget = std::move(linkTarget);

            std::string safeTime = EscapeRichText(entry.DisplayTime());
            std::string timePrefix = safeTime.empty() ? "" : fmt::format("<size=82%><color={}>{}</color></size>  ", TimeColorHex, safeTime);
            std::string detail = EscapeRichText(Truncate(text, 180));
            std::string linkSuffix;
            if (model.linkTarget.has_value())
            {
                linkSuffix = model.linkTarget->kind == Services::LiveChatLinkKind::ExternalUrl
                    ? fmt::format("  <size=82%><color={}><b>[Open link]</b></color></size>", LinkTagHex)
                    : fmt::format("  <size=82%><color={}><b>[Open map]</b></color></size>", LinkTagHex);
            }

            if (entry.IsChat())
            {
                model.displayText = fmt::format("{}{}  {}{}", timePrefix, formattedSenderName, detail, linkSuffix);
            }
            else
            {
                model.displayText = fmt::format("{}<color={}>{}</color>{}", timePrefix, LogNameColorHex, detail, linkSuffix);
            }
            return model;
        }
    }

    class ChatRowView
    {
      public:
        ChatRowView(UnityEngine::RectTransform* parent, ScoreSaberUIMaterials* materials, UIAnimator* animator,
                    std::function<void(const Services::LiveChatLinkTarget&)> openLink)
            : _animator(animator), _openLink(std::move(openLink))
        {
            auto* root = UIElements::CreateRect(parent, "ChatRow", {0.0f, 0.0f}, {ContentWidth, RowMinHeight});
            root->set_pivot({0.5f, 0.0f});
            _root = root;

            auto* bg = UIElements::CreateImage(root, "Background", {0.0f, 0.0f}, {0.0f, 0.0f});
            UIElements::Stretch(bg->get_rectTransform());
            if (materials)
            {
                materials->ConfigureRoundedRect(bg, 0.9f);
            }
            _background = bg;

            auto* text = UIElements::CreateText(root, "Text", {0.0f, 0.0f}, {0.0f, 0.0f}, MessageBaseFontSize, TMPro::TextAlignmentOptions::TopLeft);
            text->set_richText(true);
            text->set_enableWordWrapping(true);
            text->set_maxVisibleLines(6);
            text->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
            text->set_lineSpacing(TextLineSpacing);
            auto textRect = text->get_rectTransform();
            textRect->set_anchorMin({0.0f, 1.0f});
            textRect->set_anchorMax({0.0f, 1.0f});
            textRect->set_pivot({0.0f, 1.0f});
            textRect->set_anchoredPosition({RowTextPadLeft, -RowTextPadY});
            textRect->set_sizeDelta({ContentWidth - RowTextPadLeft - RowTextPadRight, RowMinHeight - RowTextPadY * 2.0f});
            _text = text;

            auto* hoverHint = BSML::Lite::AddHoverHint(bg->get_gameObject(), "");
            hoverHint->set_enabled(false);
            _hoverHint = hoverHint;

            auto* pointer = bg->get_gameObject()->AddComponent<PointerTarget*>();
            pointer->Clicked = [this]() {
                if (_linkTarget.has_value())
                {
                    UIElements::PlayClickSound();
                    if (_openLink)
                    {
                        _openLink(*_linkTarget);
                    }
                }
            };
            pointer->Hovered = [this](bool hovered) {
                if (_linkTarget.has_value() && _root && _root->get_gameObject()->get_activeInHierarchy() && _animator && _background)
                {
                    _animator->FadeColor(_background.ptr(), hovered ? LinkRowHoverFill : _restColor, UIAnimator::Quick);
                }
            };
        }

        UnityEngine::RectTransform* Root() const { return _root.ptr(); }
        const std::string& BoundKey() const { return _boundKey; }

        void SetActive(bool active)
        {
            if (_root && _root->get_gameObject()->get_activeSelf() != active)
            {
                _root->get_gameObject()->SetActive(active);
            }
        }

        void Warmup(float fontSize, std::string_view text)
        {
            _boundKey.clear();
            _boundText.clear();
            _boundFontSize = -1.0f;
            _boundHeight = -1.0f;
            SetActive(true);
            if (_text)
            {
                _text->set_fontSize(fontSize);
                _text->set_text(StringW(text));
                _text->ForceMeshUpdate(true, false);
            }
        }

        void Bind(const LiveChatRowModel& model, float y, float height, float fontSize)
        {
            SetActive(true);
            if (_root)
            {
                _root->set_anchoredPosition({0.0f, y});
            }

            bool hasLink = model.linkTarget.has_value();
            bool heightChanged = std::abs(_boundHeight - height) > 0.01f;
            bool contentSame = _boundKey == model.key
                && _boundText == model.displayText
                && std::abs(_boundFontSize - fontSize) < 0.001f
                && _boundIsChat == model.isChat
                && _boundIsSelf == model.isSelf
                && _boundHasLink == hasLink
                && !heightChanged;
            if (contentSame)
            {
                _linkTarget = model.linkTarget;
                return;
            }

            _boundKey = model.key;
            _boundText = model.displayText;
            _boundFontSize = fontSize;
            _boundHeight = height;
            _boundIsChat = model.isChat;
            _boundIsSelf = model.isSelf;
            _boundHasLink = hasLink;

            if (heightChanged && _root && _text)
            {
                _root->set_sizeDelta({ContentWidth, height});
                _text->get_rectTransform()->set_sizeDelta({ContentWidth - RowTextPadLeft - RowTextPadRight, std::max(2.0f, height - RowTextPadY * 2.0f)});
            }

            _linkTarget = model.linkTarget;
            _restColor = hasLink ? LinkRowFill
                : model.isSelf   ? SelfRowFill
                : model.isChat   ? ChatRowFill
                                 : LogRowFill;

            if (_animator && _background)
            {
                _animator->Kill(_background.ptr(), "color");
            }
            if (_background)
            {
                _background->set_color(_restColor);
                _background->set_raycastTarget(hasLink);
            }
            if (_hoverHint)
            {
                if (_hoverHint->get_enabled() != hasLink)
                {
                    _hoverHint->set_enabled(hasLink);
                }
                if (hasLink)
                {
                    std::string hint = _linkTarget->kind == Services::LiveChatLinkKind::ExternalUrl ? "Open link in browser" : "Download and open map";
                    if (_lastHint != hint)
                    {
                        _lastHint = hint;
                        _hoverHint->set_text(StringW(hint));
                    }
                }
            }
            if (_text)
            {
                _text->set_fontSize(fontSize);
                _text->set_color(model.isChat ? LeaderboardStyle::Foreground : LeaderboardStyle::Muted);
                _text->set_text(StringW(model.displayText));
            }
        }

      private:
        SafePtrUnity<UnityEngine::RectTransform> _root;
        SafePtrUnity<HMUI::ImageView> _background;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _text;
        SafePtrUnity<HMUI::HoverHint> _hoverHint;
        SafePtr<UIAnimator> _animator;
        std::function<void(const Services::LiveChatLinkTarget&)> _openLink;
        std::optional<Services::LiveChatLinkTarget> _linkTarget;
        UnityEngine::Color _restColor = ChatRowFill;
        std::string _boundKey;
        std::string _boundText;
        std::string _lastHint;
        float _boundFontSize = -1.0f;
        float _boundHeight = -1.0f;
        bool _boundIsChat = false;
        bool _boundIsSelf = false;
        bool _boundHasLink = false;
    };

    void LiveChatFloatingViewController::ctor()
    {
        INVOKE_CTOR();
        _status = DefaultStatus;
    }

    void LiveChatFloatingViewController::Construct(
        Core::Configuration::SettingsService* settings,
        Services::LudusSessionService* ludusSession,
        Services::LiveChatLinkService* linkService,
        ScoreSaberUIMaterials* materials,
        UIAnimator* animator,
        Players::Services::GameSessionService* gameSessionService)
    {
        _settings = settings;
        _ludusSession = ludusSession;
        _linkService = linkService;
        _materials = materials;
        _animator = animator;
        _gameSessionService = gameSessionService;

        if (_linkService)
        {
            _statusChangedToken = _linkService->StatusChanged.Add([this](const std::string& status, bool autoClear) {
                ApplyStatus(status, autoClear);
            });
            _resolvedTextChangedToken = _linkService->ResolvedTextChanged.Add([this]() {
                RebuildMessages();
            });
        }
    }

    void LiveChatFloatingViewController::DidActivate(bool firstActivation, bool, bool)
    {
        if (firstActivation)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::LiveChatFloatingViewController_bsml, transform, this);
            Parsed();
        }
    }

    void LiveChatFloatingViewController::OnDestroy()
    {
        if (_linkService)
        {
            _linkService->StatusChanged.Remove(_statusChangedToken);
            _linkService->ResolvedTextChanged.Remove(_resolvedTextChangedToken);
            _statusChangedToken = 0;
            _resolvedTextChangedToken = 0;
        }
        for (auto& slot : _rowPool)
        {
            slot.reset();
        }
        if (get_isActivated())
        {
            __Deactivate(true, false, false);
        }
    }

    StringW LiveChatFloatingViewController::get_chatDraft()
    {
        return StringW(_chatDraft);
    }

    void LiveChatFloatingViewController::set_chatDraft(StringW)
    {
    }

    void LiveChatFloatingViewController::ChatEntered(StringW value)
    {
        std::string message = Trim(value ? static_cast<std::string>(value) : "");
        if (message.empty())
        {
            _chatDraft.clear();
            UpdateSendButtonVisuals();
            return;
        }

        if (_ludusSession && _ludusSession->SendChatMessage(message))
        {
            _chatDraft.clear();
            _scrollOffset = 0;
            _unreadWhileScrolled = 0;
            UpdateSendButtonVisuals();
            ApplyStatus(DefaultStatus, false);
        }
        else
        {
            _chatDraft = message;
            UpdateSendButtonVisuals();
            ApplyStatus("Live chat is not connected.", true);
        }
    }

    void LiveChatFloatingViewController::ApplyState(
        const std::vector<Domain::LiveChatEntry>& messages, bool updateMessages,
        const std::string& statusValue, bool updateStatus,
        int viewerCount, bool updateViewerCount)
    {
        if (updateMessages)
        {
            size_t previousCount = _currentMessages.size();
            _currentMessages = messages;
            int delta = _currentMessages.size() > previousCount ? static_cast<int>(_currentMessages.size() - previousCount) : 0;
            if (_scrollOffset > 0 && delta > 0)
            {
                _scrollOffset += delta;
                _unreadWhileScrolled += delta;
            }
            RenderVisibleRows(_hasInitializedHistory && _scrollOffset == 0 && !_gameplayMode);
            _hasInitializedHistory = true;
        }

        if (updateStatus)
        {
            ApplyStatus(statusValue, true);
        }

        if (updateViewerCount)
        {
            std::string nextViewerStatus = viewerCount < 0
                ? ""
                : (viewerCount == 1 ? "1 viewer" : fmt::format("{} viewers", viewerCount));
            if (_viewerStatus != nextViewerStatus)
            {
                _viewerStatus = std::move(nextViewerStatus);
                UpdateViewerPill();
            }
        }
    }

    void LiveChatFloatingViewController::SetConnectionState(bool connected)
    {
        if (_connected == connected && _parsed)
        {
            return;
        }
        _connected = connected;
        UpdateHeaderVisuals();
        UpdateSendButtonVisuals();
    }

    void LiveChatFloatingViewController::SetOverlayControls(bool locked, bool hasCustomPose, bool gameplayMode)
    {
        if (_parsed && _controlsApplied && _locked == locked && _hasCustomPose == hasCustomPose && _gameplayMode == gameplayMode)
        {
            return;
        }

        bool layoutChanged = _gameplayMode != gameplayMode;
        _locked = locked;
        _hasCustomPose = hasCustomPose;
        _gameplayMode = gameplayMode;
        if (!_parsed)
        {
            return;
        }

        _controlsApplied = true;
        UpdateChromeForMode();
        if (layoutChanged)
        {
            RenderVisibleRows(false);
        }
    }

    void LiveChatFloatingViewController::SetDragging(bool dragging)
    {
        if (!_parsed || !_animator)
        {
            return;
        }
        auto borderTarget = dragging ? LeaderboardStyle::Primary : LeaderboardStyle::Hairline;
        auto gripTarget = dragging ? LeaderboardStyle::Primary : LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.45f);
        if (_cardBorder) _animator->FadeColor(_cardBorder, borderTarget, UIAnimator::Quick);
        if (_gripBar) _animator->FadeColor(_gripBar, gripTarget, UIAnimator::Quick);
    }

    void LiveChatFloatingViewController::ShowTransientStatus(const std::string& message, bool autoClear)
    {
        ApplyStatus(message, autoClear);
    }

    void LiveChatFloatingViewController::RefreshLayoutSettings()
    {
        float nextTextScale = CurrentTextScale();
        if (std::abs(_appliedTextScale - nextTextScale) < 0.001f)
        {
            return;
        }
        _appliedTextScale = nextTextScale;
        _heightCache.clear();
        RenderVisibleRows(false);
    }

    void LiveChatFloatingViewController::RestartStatusAutoClear()
    {
        if (_statusClearCoroutine)
        {
            StopCoroutine(_statusClearCoroutine);
            _statusClearCoroutine = nullptr;
        }
        if (_statusAutoClear && get_gameObject()->get_activeInHierarchy())
        {
            _statusClearCoroutine = StartCoroutine(custom_types::Helpers::CoroutineHelper::New(ClearStatusAfterDelay()));
        }
    }

    void LiveChatFloatingViewController::HideKeyboard()
    {
        if (_chatKeyboard && _keyboardParser && _keyboardParser->parserParams)
        {
            _keyboardParser->parserParams->EmitEvent("hide-chat-keyboard");
        }
    }

    void LiveChatFloatingViewController::Parsed()
    {
        _parsed = true;
        _appliedTextScale = CurrentTextScale();

        auto* root = get_gameObject()->GetComponent<UnityEngine::RectTransform*>();
        root->set_anchorMin({0.0f, 0.0f});
        root->set_anchorMax({1.0f, 1.0f});
        root->set_offsetMin({0.0f, 0.0f});
        root->set_offsetMax({0.0f, 0.0f});
        root->set_pivot({0.5f, 0.5f});

        BuildFrame(root);
        BuildHeader(root);
        BuildMessageFeed(root);
        BuildToast(root);
        BuildFooter(root);
        WarmupRendering();

        _controlsApplied = true;
        UpdateChromeForMode();
        UpdateHeaderVisuals();
        UpdateViewerPill();
        UpdateToastVisuals();
        UpdateSendButtonVisuals();
        RenderVisibleRows(false);
    }

    void LiveChatFloatingViewController::WarmupRendering()
    {
        float chatFontSize = MessageFontSize(true);
        std::string richWarmup = fmt::format("<size=82%>00:00</size> <b>{}</b> {}", GlyphWarmupText, GlyphWarmupText);
        if (_measureText)
        {
            _measureText->set_fontSize(chatFontSize);
            _measureText->GetPreferredValues(StringW(richWarmup), MessageTextWidth, std::numeric_limits<float>::infinity());
        }

        for (auto& slot : _rowPool)
        {
            if (slot)
            {
                slot->Warmup(chatFontSize, richWarmup);
            }
        }

        UnityEngine::Canvas::ForceUpdateCanvases();

        Domain::LiveChatEntry warmupEntry;
        warmupEntry.messageId = "__warmup__";
        warmupEntry.matchId = "__warmup__";
        warmupEntry.senderName = "Warmup";
        warmupEntry.senderPlayerId = "0";
        warmupEntry.kind = ::ScoreSaber::Live::V1::LiveChatMessageKind::Chat;
        warmupEntry.text = "bsr 25f warmup";
        warmupEntry.createdAtUnixMs = 1700000000000LL;
        warmupEntry.roomSequence = 1;
        ApplyState({warmupEntry}, true, "", false, 1, true);
        UnityEngine::Canvas::ForceUpdateCanvases();

        _currentMessages.clear();
        _rowModelCache.clear();
        _heightCache.clear();
        _seenMessageKeys.clear();
        _hasInitializedHistory = false;
        _viewerStatus.clear();
    }

    void LiveChatFloatingViewController::BuildFrame(UnityEngine::RectTransform* root)
    {
        _cardFill = UIElements::CreateImage(root, "CardFill", {0.0f, 0.0f}, {ChatWidth, ChatHeight});
        _materials->ConfigureRoundedRect(_cardFill, 1.6f);
        _cardFill->set_color(CardFillMenu());

        _cardBorder = UIElements::CreateImage(root, "CardBorder", {0.0f, 0.0f}, {ChatWidth, ChatHeight});
        _materials->ConfigureOutlinedRect(_cardBorder, 1.6f);
        _cardBorder->set_color(LeaderboardStyle::Hairline);
    }

    void LiveChatFloatingViewController::BuildHeader(UnityEngine::RectTransform* root)
    {
        _gripBar = UIElements::CreateImage(root, "GripBar", {0.0f, 39.1f}, {18.0f, 0.9f});
        _materials->ConfigureRoundedRect(_gripBar, ScoreSaberUIMaterials::CapsuleRadius(0.9f));
        _gripBar->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.45f));

        auto* logo = UIElements::CreateImage(root, "Logo", {-47.0f, 35.2f}, {4.0f, 4.0f});
        ScoreSaberAssets::SetImageResource(logo, "ScoreSaber.Resources.logo.png");
        logo->set_preserveAspect(true);
        logo->set_color(UnityEngine::Color::get_white());

        auto* title = UIElements::CreateText(root, "Title", {-34.6f, 35.2f}, {18.5f, 5.2f}, 3.4f, TMPro::TextAlignmentOptions::CaplineLeft);
        title->set_fontStyle(TMPro::FontStyles::Bold);
        title->set_text("Live Chat");
        title->set_color(LeaderboardStyle::Foreground);

        _connectionDot = UIElements::CreateImage(root, "ConnectionDot", {-24.0f, 35.2f}, {1.6f, 1.6f});
        _materials->ConfigureRoundedRect(_connectionDot, ScoreSaberUIMaterials::CapsuleRadius(1.6f));
        _connectionDot->set_color(ConnectedDotColor);

        _viewerPill = UIElements::CreateRect(root, "ViewerPill", {-12.2f, 35.2f}, {19.5f, 4.2f});
        auto* viewerBg = UIElements::CreateImage(_viewerPill, "Background", {0.0f, 0.0f}, {19.5f, 4.2f});
        _materials->ConfigureRoundedRect(viewerBg, ScoreSaberUIMaterials::CapsuleRadius(4.2f));
        viewerBg->set_color({0.11f, 0.13f, 0.18f, 0.85f});
        _viewerText = UIElements::CreateText(_viewerPill, "Label", {0.0f, 0.0f}, {17.5f, 4.0f}, 2.15f, TMPro::TextAlignmentOptions::Capline);
        _viewerText->set_fontStyle(TMPro::FontStyles::Bold);
        _viewerText->set_color(LeaderboardStyle::Muted);

        _resetButton = CreateHeaderIconButton(root, "ResetPose", {32.0f, 35.2f}, {5.4f, 5.0f},
            ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.icons.restart.png"), "Reset chat position", [this]() {
                UIElements::PlayClickSound();
                ResetPoseRequested.Invoke();
            });

        _lockButton = UIElements::CreateImage(root, "LockButton", {42.5f, 35.2f}, {13.2f, 5.0f});
        _materials->ConfigureOutlinedRect(_lockButton, 0.85f);
        _lockButton->set_color(LeaderboardStyle::Control);
        _lockButton->set_raycastTarget(true);
        _lockLabel = UIElements::CreateText(_lockButton->get_rectTransform(), "Label", {0.0f, 0.0f}, {12.2f, 4.6f}, 2.3f, TMPro::TextAlignmentOptions::Capline);
        _lockLabel->set_fontStyle(TMPro::FontStyles::Bold);
        BSML::Lite::AddHoverHint(_lockButton->get_gameObject(), "Lock or unlock chat dragging");
        auto* lockTarget = _lockButton->get_gameObject()->AddComponent<PointerTarget*>();
        lockTarget->Clicked = [this]() {
            UIElements::PlayClickSound();
            LockToggled.Invoke();
        };
        lockTarget->Hovered = [this](bool hovered) {
            if (_lockButton)
            {
                _lockButton->set_color((hovered || _locked) ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
            }
        };

        auto* headerSeparator = UIElements::CreateImage(root, "HeaderSeparator", {0.0f, 30.8f}, {ContentWidth, 0.2f});
        headerSeparator->set_color(LeaderboardStyle::Separator);
    }

    void LiveChatFloatingViewController::BuildMessageFeed(UnityEngine::RectTransform* root)
    {
        _emptyText = UIElements::CreateText(root, "EmptyText", {0.0f, 0.0f}, {ContentWidth, 6.0f}, 2.9f, TMPro::TextAlignmentOptions::Center);
        _emptyText->set_text("No messages yet");
        _emptyText->set_color(LeaderboardStyle::Muted);

        for (int i = 0; i < PooledRowCount; ++i)
        {
            _rowPool[i] = std::make_unique<ChatRowView>(root, _materials, _animator, [this](const Services::LiveChatLinkTarget& target) {
                OpenLink(target);
            });
            _rowPool[i]->SetActive(false);
        }

        _jumpLatestButton = UIElements::CreateImage(root, "JumpLatest", {0.0f, -26.8f}, {24.0f, 4.8f});
        _materials->ConfigureRoundedRect(_jumpLatestButton, ScoreSaberUIMaterials::CapsuleRadius(4.8f));
        _jumpLatestButton->set_color(LeaderboardStyle::Primary);
        _jumpLatestButton->set_raycastTarget(true);
        _jumpLatestLabel = UIElements::CreateText(_jumpLatestButton->get_rectTransform(), "Label", {0.0f, 0.0f}, {22.0f, 4.4f}, 2.3f, TMPro::TextAlignmentOptions::Capline);
        _jumpLatestLabel->set_fontStyle(TMPro::FontStyles::Bold);
        _jumpLatestLabel->set_color(LeaderboardStyle::Background);
        _jumpLatestLabel->set_text("Latest");
        auto* jumpTarget = _jumpLatestButton->get_gameObject()->AddComponent<PointerTarget*>();
        jumpTarget->Clicked = [this]() { JumpToLatest(); };
        jumpTarget->Hovered = [this](bool hovered) {
            if (_jumpLatestButton) _jumpLatestButton->set_color(hovered ? LeaderboardStyle::PrimaryHover : LeaderboardStyle::Primary);
        };
        _jumpLatestButton->get_gameObject()->SetActive(false);

        _measureText = UIElements::CreateText(root, "MeasureText", {0.0f, 0.0f}, {MessageTextWidth, ChatHeight}, MessageBaseFontSize, TMPro::TextAlignmentOptions::TopLeft);
        _measureText->set_richText(true);
        _measureText->set_enableWordWrapping(true);
        _measureText->set_maxVisibleLines(6);
        _measureText->set_lineSpacing(TextLineSpacing);
        _measureText->set_enabled(false);
    }

    void LiveChatFloatingViewController::BuildToast(UnityEngine::RectTransform* root)
    {
        _toastRoot = UIElements::CreateRect(root, "Toast", {0.0f, -26.8f}, {ContentWidth - 2.0f, 5.4f});
        auto* toastBg = UIElements::CreateImage(_toastRoot, "Background", {0.0f, 0.0f}, {ContentWidth - 2.0f, 5.4f});
        _materials->ConfigureRoundedRect(toastBg, 0.85f);
        toastBg->set_color(ToastBackground);

        _toastText = UIElements::CreateText(_toastRoot, "Text", {0.0f, 0.0f}, {ContentWidth - 6.8f, 4.8f}, 2.35f, TMPro::TextAlignmentOptions::CaplineLeft);
        _toastText->set_color(LeaderboardStyle::Foreground);
        _toastText->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        _toastRoot->get_gameObject()->SetActive(false);
    }

    void LiveChatFloatingViewController::BuildFooter(UnityEngine::RectTransform* root)
    {
        auto* footerSep = UIElements::CreateImage(root, "FooterSeparator", {0.0f, -31.2f}, {ContentWidth, 0.2f});
        footerSep->set_color(LeaderboardStyle::Separator);
        _footerSeparator = footerSep->get_rectTransform();

        _footerRoot = UIElements::CreateRect(root, "Footer", {0.0f, -35.8f}, {ContentWidth, 6.2f});

        HMUI::ImageView* upIcon = nullptr;
        HMUI::ImageView* downIcon = nullptr;
        _scrollUpButton = CreateFooterIconButton(_footerRoot, "ScrollUp", {-46.0f, 0.0f}, {6.4f, 5.8f},
            ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.icons.caret-up.png"), "Older messages", upIcon, [this]() { ScrollBy(ScrollStep); });
        _scrollUpIcon = upIcon;
        _scrollDownButton = CreateFooterIconButton(_footerRoot, "ScrollDown", {-38.6f, 0.0f}, {6.4f, 5.8f},
            ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.icons.caret-down.png"), "Newer messages", downIcon, [this]() { ScrollBy(-ScrollStep); });
        _scrollDownIcon = downIcon;

        _sendButton = UIElements::CreateImage(_footerRoot, "SendButton", {7.6f, 0.0f}, {83.2f, 5.8f});
        _materials->ConfigureOutlinedRect(_sendButton, 0.9f);
        _sendButton->set_color(LeaderboardStyle::Control);
        _sendButton->set_raycastTarget(true);
        _sendLabel = UIElements::CreateText(_sendButton->get_rectTransform(), "Label", {0.0f, 0.0f}, {78.0f, 5.2f}, 2.6f, TMPro::TextAlignmentOptions::Capline);
        _sendLabel->set_fontStyle(TMPro::FontStyles::Bold);
        _sendLabel->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        _sendLabel->set_color(LeaderboardStyle::Foreground);
        auto* sendTarget = _sendButton->get_gameObject()->AddComponent<PointerTarget*>();
        sendTarget->Clicked = [this]() {
            UIElements::PlayClickSound();
            OpenKeyboard();
        };
        sendTarget->Hovered = [this](bool hovered) {
            if (_sendButton) _sendButton->set_color(hovered ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        };
    }

    HMUI::ImageView* LiveChatFloatingViewController::CreateHeaderIconButton(
        UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 pos, UnityEngine::Vector2 size,
        UnityEngine::Sprite* sprite, std::string_view hint, std::function<void()> onClick)
    {
        auto* button = UIElements::CreateImage(parent, name, pos, size);
        _materials->ConfigureOutlinedRect(button, 0.85f);
        button->set_color(LeaderboardStyle::Control);
        button->set_raycastTarget(true);

        auto* icon = UIElements::CreateImage(button->get_rectTransform(), "Icon", {0.0f, 0.0f}, {2.6f, 2.6f});
        icon->set_sprite(sprite);
        icon->set_preserveAspect(true);
        icon->set_color(LeaderboardStyle::Foreground);

        BSML::Lite::AddHoverHint(button->get_gameObject(), StringW(hint));
        auto* target = button->get_gameObject()->AddComponent<PointerTarget*>();
        target->Clicked = std::move(onClick);
        SafePtrUnity<HMUI::ImageView> safeButton(button);
        target->Hovered = [safeButton](bool hovered) {
            if (safeButton) safeButton->set_color(hovered ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        };
        return button;
    }

    HMUI::ImageView* LiveChatFloatingViewController::CreateFooterIconButton(
        UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 pos, UnityEngine::Vector2 size,
        UnityEngine::Sprite* sprite, std::string_view hint, HMUI::ImageView*& outIcon, std::function<void()> onClick)
    {
        auto* button = UIElements::CreateImage(parent, name, pos, size);
        _materials->ConfigureOutlinedRect(button, 0.85f);
        button->set_color(LeaderboardStyle::Control);
        button->set_raycastTarget(true);

        outIcon = UIElements::CreateImage(button->get_rectTransform(), "Icon", {0.0f, 0.0f}, {2.4f, 2.4f});
        outIcon->set_sprite(sprite);
        outIcon->set_preserveAspect(true);
        outIcon->set_color(LeaderboardStyle::Foreground);

        BSML::Lite::AddHoverHint(button->get_gameObject(), StringW(hint));
        auto* target = button->get_gameObject()->AddComponent<PointerTarget*>();
        SafePtrUnity<HMUI::ImageView> safeButton(button);
        target->Clicked = [safeButton, onClick = std::move(onClick)]() {
            if (safeButton && safeButton->get_raycastTarget())
            {
                UIElements::PlayClickSound();
                onClick();
            }
        };
        target->Hovered = [safeButton](bool hovered) {
            if (safeButton && safeButton->get_raycastTarget())
            {
                safeButton->set_color(hovered ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
            }
        };
        return button;
    }

    void LiveChatFloatingViewController::RebuildMessages()
    {
        _rowModelCache.clear();
        _heightCache.clear();
        RenderVisibleRows(false);
    }

    const LiveChatRowModel& LiveChatFloatingViewController::GetOrBuildRowModel(const Domain::LiveChatEntry& entry, const std::string& localPlayerId)
    {
        std::string key = entry.Key();
        if (auto it = _rowModelCache.find(key); it != _rowModelCache.end())
        {
            return it->second;
        }
        if (_rowModelCache.size() > 256)
        {
            _rowModelCache.clear();
        }
        auto [inserted, _] = _rowModelCache.emplace(
            key,
            BuildRowModel(
                entry,
                _linkService ? _linkService->FirstLink(entry.text) : std::nullopt,
                _linkService ? _linkService->DisplaySenderRichName(entry) : entry.senderName,
                _linkService ? _linkService->DisplayText(entry) : entry.text,
                localPlayerId));
        return inserted->second;
    }

    void LiveChatFloatingViewController::RenderVisibleRows(bool animateNew)
    {
        if (!_parsed)
        {
            return;
        }

        ClampScrollOffset();
        int totalCount = static_cast<int>(_currentMessages.size());
        bool hasMessages = totalCount > 0;
        if (_emptyText)
        {
            _emptyText->get_gameObject()->SetActive(!hasMessages);
        }
        if (!hasMessages)
        {
            for (auto& slot : _rowPool)
            {
                if (slot) slot->SetActive(false);
            }
            UpdateScrollControls(false);
            return;
        }

        std::string localPlayerId = _gameSessionService ? _gameSessionService->GetLocalPlayerId() : "";
        float bottomY = (_gameplayMode ? FeedBottomGameplayY : FeedBottomMenuY) + (HasStatusLine() ? 6.4f : 0.0f);
        float y = bottomY;
        int endIndex = totalCount - 1 - _scrollOffset;
        int visibleCount = 0;
        int oldestRenderedIndex = endIndex + 1;

        for (int i = endIndex; i >= 0 && visibleCount < PooledRowCount; --i)
        {
            const auto& model = GetOrBuildRowModel(_currentMessages[i], localPlayerId);
            float rowHeight = MeasureRowHeight(model);
            if (y + rowHeight > FeedTopY)
            {
                break;
            }
            _visibleScratch[visibleCount++] = {&model, y, rowHeight};
            y += rowHeight + RowGap;
            oldestRenderedIndex = i;
        }

        _slotClaimed.fill(false);

        for (int i = 0; i < visibleCount; ++i)
        {
            const std::string& key = _visibleScratch[i].model->key;
            int matched = -1;
            for (int s = 0; s < PooledRowCount; ++s)
            {
                if (!_slotClaimed[s] && _rowPool[s] && _rowPool[s]->BoundKey() == key)
                {
                    matched = s;
                    _slotClaimed[s] = true;
                    break;
                }
            }
            _visibleSlotIndex[i] = matched;
        }

        int nextFreeSlot = 0;
        for (int i = 0; i < visibleCount; ++i)
        {
            int slotIdx = _visibleSlotIndex[i];
            if (slotIdx < 0)
            {
                while (nextFreeSlot < PooledRowCount && _slotClaimed[nextFreeSlot])
                {
                    ++nextFreeSlot;
                }
                slotIdx = nextFreeSlot++;
                _slotClaimed[slotIdx] = true;
            }

            const auto& layout = _visibleScratch[i];
            auto& slot = _rowPool[slotIdx];
            bool isNew = _seenMessageKeys.insert(layout.model->key).second;
            slot->Bind(*layout.model, layout.y, layout.height, MessageFontSize(layout.model->isChat));
            if (_animator)
            {
                if (animateNew && isNew)
                {
                    _animator->Appear(slot->Root(), {0.0f, -1.8f}, UIAnimator::Quick);
                }
                else
                {
                    _animator->ResetAppear(slot->Root());
                }
            }
        }

        for (int i = 0; i < PooledRowCount; ++i)
        {
            if (!_slotClaimed[i] && _rowPool[i])
            {
                _rowPool[i]->SetActive(false);
            }
        }

        if (_seenMessageKeys.size() > 256)
        {
            _seenMessageKeys.clear();
            for (int i = oldestRenderedIndex; i <= endIndex; ++i)
            {
                _seenMessageKeys.insert(_currentMessages[i].Key());
            }
        }

        UpdateScrollControls(oldestRenderedIndex > 0);
    }

    void LiveChatFloatingViewController::ScrollBy(int delta)
    {
        int maxOffset = std::max(0, static_cast<int>(_currentMessages.size()) - 1);
        int nextOffset = std::clamp(_scrollOffset + delta, 0, maxOffset);
        if (nextOffset == _scrollOffset)
        {
            return;
        }
        _scrollOffset = nextOffset;
        if (_scrollOffset == 0)
        {
            _unreadWhileScrolled = 0;
        }
        RenderVisibleRows(false);
    }

    void LiveChatFloatingViewController::JumpToLatest()
    {
        UIElements::PlayClickSound();
        _scrollOffset = 0;
        _unreadWhileScrolled = 0;
        RenderVisibleRows(false);
    }

    void LiveChatFloatingViewController::ClampScrollOffset()
    {
        int maxOffset = std::max(0, static_cast<int>(_currentMessages.size()) - 1);
        if (_scrollOffset > maxOffset)
        {
            _scrollOffset = maxOffset;
        }
        if (_scrollOffset == 0)
        {
            _unreadWhileScrolled = 0;
        }
    }

    void LiveChatFloatingViewController::UpdateScrollControls(bool canScrollUp)
    {
        bool canScrollDown = _scrollOffset > 0;
        SetIconButtonEnabled(_scrollUpButton, _scrollUpIcon, canScrollUp);
        SetIconButtonEnabled(_scrollDownButton, _scrollDownIcon, canScrollDown);

        bool showJump = canScrollDown && !_gameplayMode && !HasStatusLine();
        if (_jumpLatestButton)
        {
            _jumpLatestButton->get_gameObject()->SetActive(showJump);
            if (showJump && _jumpLatestLabel)
            {
                std::string label = _unreadWhileScrolled > 0
                    ? (_unreadWhileScrolled == 1 ? "1 new message" : fmt::format("{} new messages", _unreadWhileScrolled))
                    : "Back to latest";
                _jumpLatestLabel->set_text(StringW(label));
                _jumpLatestButton->get_transform()->SetAsLastSibling();
            }
        }
    }

    void LiveChatFloatingViewController::UpdateChromeForMode()
    {
        if (!_parsed)
        {
            return;
        }

        if (_cardFill) _cardFill->set_color(_gameplayMode ? CardFillGameplay() : CardFillMenu());
        if (_gripBar) _gripBar->get_gameObject()->SetActive(!_locked && !_gameplayMode);
        if (_lockButton) _lockButton->get_gameObject()->SetActive(!_gameplayMode);
        if (_resetButton) _resetButton->get_gameObject()->SetActive(!_gameplayMode && !_locked && _hasCustomPose);
        if (_footerSeparator) _footerSeparator->get_gameObject()->SetActive(!_gameplayMode);
        if (_footerRoot) _footerRoot->get_gameObject()->SetActive(!_gameplayMode);

        if (_lockLabel)
        {
            _lockLabel->set_text(_locked ? "Locked" : "Lock");
            _lockLabel->set_color(_locked ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);
        }
        if (_lockButton)
        {
            _lockButton->set_color(_locked ? LeaderboardStyle::Primary : LeaderboardStyle::Control);
        }

        if (_gameplayMode)
        {
            if (_jumpLatestButton) _jumpLatestButton->get_gameObject()->SetActive(false);
            HideKeyboard();
        }
    }

    void LiveChatFloatingViewController::UpdateHeaderVisuals()
    {
        if (!_parsed || !_connectionDot)
        {
            return;
        }
        _connectionDot->set_color(_connected ? ConnectedDotColor : LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.5f));
    }

    void LiveChatFloatingViewController::UpdateViewerPill()
    {
        if (!_parsed || !_viewerPill)
        {
            return;
        }
        bool visible = !_viewerStatus.empty();
        _viewerPill->get_gameObject()->SetActive(visible);
        if (visible && _viewerText)
        {
            _viewerText->set_text(StringW(_viewerStatus));
        }
    }

    void LiveChatFloatingViewController::UpdateSendButtonVisuals()
    {
        if (!_parsed || !_sendLabel)
        {
            return;
        }

        if (!_chatDraft.empty())
        {
            _sendLabel->set_text(StringW("Draft: " + Truncate(_chatDraft, 32)));
            _sendLabel->set_color(LeaderboardStyle::Primary);
        }
        else if (_connected)
        {
            _sendLabel->set_text("Send message");
            _sendLabel->set_color(LeaderboardStyle::Foreground);
        }
        else
        {
            _sendLabel->set_text("Chat disconnected");
            _sendLabel->set_color(LeaderboardStyle::Muted);
        }
    }

    void LiveChatFloatingViewController::UpdateToastVisuals()
    {
        if (!_parsed || !_toastRoot)
        {
            return;
        }

        bool visible = HasStatusLine();
        _toastRoot->get_gameObject()->SetActive(visible);
        if (visible && _toastText)
        {
            float toastY = (_gameplayMode ? FeedBottomGameplayY : FeedBottomMenuY) + 2.7f;
            _toastRoot->set_anchoredPosition({0.0f, toastY});
            _toastText->set_text(StringW(_status));
            _toastRoot->SetAsLastSibling();
            if (_animator)
            {
                _animator->Appear(_toastRoot, {0.0f, -1.2f}, UIAnimator::Quick);
            }
        }

        RenderVisibleRows(false);
    }

    void LiveChatFloatingViewController::ApplyStatus(const std::string& value, bool autoClear)
    {
        std::string nextStatus = Trim(value).empty() ? DefaultStatus : value;
        bool changed = _status != nextStatus;
        _status = std::move(nextStatus);
        _statusAutoClear = autoClear && HasStatusLine();
        RestartStatusAutoClear();
        if (changed || HasStatusLine())
        {
            UpdateToastVisuals();
        }
    }

    custom_types::Helpers::Coroutine LiveChatFloatingViewController::ClearStatusAfterDelay()
    {
        co_yield reinterpret_cast<System::Collections::IEnumerator*>(UnityEngine::WaitForSeconds::New_ctor(StatusAutoClearSeconds));
        _statusAutoClear = false;
        _statusClearCoroutine = nullptr;
        if (_status != DefaultStatus)
        {
            _status = DefaultStatus;
            UpdateToastVisuals();
            RenderVisibleRows(false);
        }
    }

    void LiveChatFloatingViewController::OpenLink(const Services::LiveChatLinkTarget& target)
    {
        SafePtr<Services::LiveChatLinkService> linkService(_linkService);
        Utils::Async::Run([linkService, target] {
            if (linkService)
            {
                linkService->Open(target, CancellationToken{});
            }
        });
    }

    float LiveChatFloatingViewController::CurrentTextScale() const
    {
        float raw = _settings ? _settings->LiveChatOverlayTextScale() : 1.25f;
        return std::clamp(raw, 0.9f, 1.8f);
    }

    float LiveChatFloatingViewController::MessageFontSize(bool isChat) const
    {
        return (isChat ? MessageBaseFontSize : LogBaseFontSize) * CurrentTextScale();
    }

    bool LiveChatFloatingViewController::HasStatusLine() const
    {
        return !_status.empty() && _status != DefaultStatus;
    }

    float LiveChatFloatingViewController::MeasureRowHeight(const LiveChatRowModel& model)
    {
        float scale = CurrentTextScale();
        if (auto it = _heightCache.find(model.key); it != _heightCache.end()
            && it->second.text == model.displayText
            && std::abs(it->second.scale - scale) < 0.001f)
        {
            return it->second.height;
        }

        float minHeight = (model.isChat ? RowMinHeight : 4.8f) * scale;
        float measured = minHeight;
        if (_measureText)
        {
            _measureText->set_fontSize(MessageFontSize(model.isChat));
            auto preferred = _measureText->GetPreferredValues(StringW(model.displayText), MessageTextWidth, std::numeric_limits<float>::infinity());
            if (std::isfinite(preferred.y) && preferred.y > 0.0f)
            {
                measured = std::max(minHeight, preferred.y + RowTextPadY * 2.0f);
            }
        }

        if (_heightCache.size() > 160)
        {
            _heightCache.clear();
        }
        _heightCache[model.key] = {model.displayText, scale, measured};
        return measured;
    }

    void LiveChatFloatingViewController::EnsureKeyboard()
    {
        if (_chatKeyboard)
        {
            return;
        }
        _keyboardParser = BSML::parse_and_construct(KeyboardMarkup, transform, this);
        if (!_chatKeyboard)
        {
            _chatKeyboard = GetComponentInChildren<BSML::ModalKeyboard*>(true);
        }
        UIElements::FixModalKeyboard(_chatKeyboard);
    }

    void LiveChatFloatingViewController::OpenKeyboard()
    {
        EnsureKeyboard();
        if (!_chatKeyboard)
        {
            return;
        }
        UIElements::FixModalKeyboard(_chatKeyboard);
        PositionKeyboard();
        EnsureKeyboardDismissZones();
        if (_keyboardParser && _keyboardParser->parserParams)
        {
            _keyboardParser->parserParams->EmitEvent("open-chat-keyboard");
        }
        UIElements::FixModalKeyboard(_chatKeyboard);
        _chatKeyboard->SetText(StringW(_chatDraft));
        StartCoroutine(custom_types::Helpers::CoroutineHelper::New(PositionKeyboardNextFrame()));
    }

    custom_types::Helpers::Coroutine LiveChatFloatingViewController::PositionKeyboardNextFrame()
    {
        co_yield nullptr;
        PositionKeyboard();
        EnsureKeyboardDismissZones();
        if (_chatKeyboard)
        {
            UIElements::FixModalKeyboard(_chatKeyboard);
            _chatKeyboard->SetText(StringW(_chatDraft));
        }
    }

    void LiveChatFloatingViewController::PositionKeyboard()
    {
        if (!_chatKeyboard)
        {
            return;
        }
        auto* rectTransform = _chatKeyboard->GetComponent<UnityEngine::RectTransform*>();
        if (!rectTransform)
        {
            return;
        }
        ApplyKeyboardSizing(rectTransform);

        auto mainCamera = UnityEngine::Camera::get_main();
        if (mainCamera)
        {
            auto camT = mainCamera->get_transform();
            auto camPos = camT->get_position();
            auto camFwd = camT->get_forward();
            auto camUp = camT->get_up();
            UnityEngine::Vector3 pos {
                camPos.x + camFwd.x * KeyboardDistance + camUp.x * KeyboardVerticalOffset,
                camPos.y + camFwd.y * KeyboardDistance + camUp.y * KeyboardVerticalOffset,
                camPos.z + camFwd.z * KeyboardDistance + camUp.z * KeyboardVerticalOffset
            };
            UnityEngine::Vector3 dir {pos.x - camPos.x, pos.y - camPos.y, pos.z - camPos.z};
            rectTransform->set_position(pos);
            rectTransform->set_rotation(UnityEngine::Quaternion::LookRotation(dir, camUp));
            rectTransform->set_localScale({1.0f, 1.0f, 1.0f});
            return;
        }

        rectTransform->set_anchorMin({0.5f, 0.0f});
        rectTransform->set_anchorMax({0.5f, 0.0f});
        rectTransform->set_pivot({0.5f, 0.5f});
        rectTransform->set_anchoredPosition({0.0f, -52.0f});
        rectTransform->set_localScale({1.0f, 1.0f, 1.0f});
    }

    void LiveChatFloatingViewController::ApplyKeyboardSizing(UnityEngine::RectTransform* rectTransform)
    {
        rectTransform->set_sizeDelta({KeyboardWidth, KeyboardHeight});
        if (auto bgTransform = rectTransform->Find("BG"))
        {
            if (auto* bg = bgTransform->GetComponent<UnityEngine::RectTransform*>())
            {
                bg->set_anchorMin({0.5f, 0.5f});
                bg->set_anchorMax({0.5f, 0.5f});
                bg->set_pivot({0.5f, 0.5f});
                bg->set_anchoredPosition({0.0f, 0.0f});
                bg->set_sizeDelta({KeyboardWidth, KeyboardHeight});
                bg->set_localScale({1.0f, 1.0f, 1.0f});
                if (auto* bgImage = bg->GetComponent<HMUI::ImageView*>())
                {
                    _materials->ConfigureRoundedRect(bgImage, 1.4f);
                    bgImage->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Card, 0.96f));
                }
            }
        }

        if (auto keyboardParent = rectTransform->Find("KeyboardParent"))
        {
            if (auto* kpRect = keyboardParent->GetComponent<UnityEngine::RectTransform*>())
            {
                kpRect->set_anchoredPosition({0.0f, 0.0f});
                kpRect->set_sizeDelta({KeyboardWidth, KeyboardHeight});
            }
            keyboardParent->set_localScale({KeyboardContentScale, KeyboardContentScale, KeyboardContentScale});
        }
    }

    void LiveChatFloatingViewController::EnsureKeyboardDismissZones()
    {
        if (_keyboardDismissZonesObject || !_chatKeyboard)
        {
            return;
        }

        auto* go = UnityEngine::GameObject::New_ctor("Live Chat Keyboard Outside Dismiss Zones");
        go->set_layer(5);
        auto* root = go->AddComponent<UnityEngine::RectTransform*>();
        root->SetParent(_chatKeyboard->get_transform(), false);
        root->SetAsFirstSibling();
        root->set_anchorMin({0.5f, 0.5f});
        root->set_anchorMax({0.5f, 0.5f});
        root->set_pivot({0.5f, 0.5f});
        root->set_anchoredPosition({0.0f, 0.0f});
        root->set_sizeDelta({0.0f, 0.0f});
        root->set_localScale({1.0f, 1.0f, 1.0f});
        _keyboardDismissZonesObject = go;

        float sideWidth = (KeyboardDismissWidth - KeyboardWidth) * 0.5f;
        float verticalHeight = (KeyboardDismissHeight - KeyboardHeight) * 0.5f;
        AddKeyboardDismissZone(root, {-(KeyboardWidth * 0.5f) - (sideWidth * 0.5f), 0.0f}, {sideWidth, KeyboardDismissHeight});
        AddKeyboardDismissZone(root, {(KeyboardWidth * 0.5f) + (sideWidth * 0.5f), 0.0f}, {sideWidth, KeyboardDismissHeight});
        AddKeyboardDismissZone(root, {0.0f, (KeyboardHeight * 0.5f) + (verticalHeight * 0.5f)}, {KeyboardWidth, verticalHeight});
        AddKeyboardDismissZone(root, {0.0f, -(KeyboardHeight * 0.5f) - (verticalHeight * 0.5f)}, {KeyboardWidth, verticalHeight});
    }

    void LiveChatFloatingViewController::AddKeyboardDismissZone(UnityEngine::Transform* parent, UnityEngine::Vector2 anchoredPosition, UnityEngine::Vector2 sizeDelta)
    {
        auto* go = UnityEngine::GameObject::New_ctor("Dismiss Zone");
        go->set_layer(5);
        auto* rect = go->AddComponent<UnityEngine::RectTransform*>();
        rect->SetParent(parent, false);
        rect->set_anchorMin({0.5f, 0.5f});
        rect->set_anchorMax({0.5f, 0.5f});
        rect->set_pivot({0.5f, 0.5f});
        rect->set_anchoredPosition(anchoredPosition);
        rect->set_sizeDelta(sizeDelta);
        rect->set_localScale({1.0f, 1.0f, 1.0f});

        auto* image = go->AddComponent<HMUI::ImageView*>();
        image->set_material(BSML::Helpers::GetUINoGlowMat());
        image->set_sprite(BSML::Utilities::ImageResources::GetBlankSprite());
        image->set_color(UnityEngine::Color::get_clear());
        image->set_raycastTarget(true);

        auto* target = go->AddComponent<PointerTarget*>();
        target->Clicked = [this]() { HideKeyboard(); };
    }
}
