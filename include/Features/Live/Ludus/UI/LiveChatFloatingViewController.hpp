#pragma once
#include <beatsaber-hook/shared/stringw.hpp>

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Live/Ludus/Domain/LiveChatEntry.hpp"
#include "Features/Live/Ludus/Services/LiveChatLinkService.hpp"
#include "Features/Live/Ludus/Services/LudusSessionService.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/HoverHint.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ViewController.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/Coroutine.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/Transform.hpp>
#include <UnityEngine/Vector2.hpp>
#include <bsml/shared/BSML/Components/Keyboard/ModalKeyboard.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/coroutine.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ScoreSaber::Features::Live::Ludus::UI
{
    struct LiveChatRowModel
    {
        std::string key;
        bool isChat = false;
        bool isSelf = false;
        std::optional<Services::LiveChatLinkTarget> linkTarget;
        std::string displayText;
    };

    class ChatRowView;
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Live::Ludus::UI, LiveChatFloatingViewController, HMUI::ViewController) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(Services::LudusSessionService*, _ludusSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Services::LiveChatLinkService*, _linkService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::GameSessionService*, _gameSessionService);

    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _cardFill);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _cardBorder);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _gripBar);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _connectionDot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _viewerPill);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _viewerText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _resetButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _lockButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _lockLabel);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _footerSeparator);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _footerRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _scrollUpButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _scrollUpIcon);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _scrollDownButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _scrollDownIcon);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _sendButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _sendLabel);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::ImageView>, _jumpLatestButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _jumpLatestLabel);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _emptyText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _toastRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _toastText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedTextMeshPro>, _measureText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<BSML::ModalKeyboard>, _chatKeyboard);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::GameObject>, _keyboardDismissZonesObject);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::Coroutine*, _statusClearCoroutine);

    DECLARE_INSTANCE_METHOD(StringW, get_chatDraft);
    DECLARE_INSTANCE_METHOD(void, set_chatDraft, StringW value);
    DECLARE_INSTANCE_METHOD(void, ChatEntered, StringW value);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnDestroy, &HMUI::ViewController::OnDestroy);

    DECLARE_INJECT_METHOD(void, Construct,
                          Core::Configuration::SettingsService* settings,
                          Services::LudusSessionService* ludusSession,
                          Services::LiveChatLinkService* linkService,
                          Core::Presentation::ScoreSaberUIMaterials* materials,
                          Core::Presentation::UIAnimator* animator,
                          Players::Services::GameSessionService* gameSessionService);
    DECLARE_CTOR(ctor);

  public:
    static constexpr float ChatWidth = 104.0f;
    static constexpr float ChatHeight = 82.0f;
    static constexpr int PooledRowCount = 12;

    Utils::Event<> LockToggled;
    Utils::Event<> ResetPoseRequested;

    void ApplyState(const std::vector<Domain::LiveChatEntry>& messages, bool updateMessages,
                    const std::string& statusValue, bool updateStatus,
                    int viewerCount, bool updateViewerCount);
    void SetConnectionState(bool connected);
    void SetOverlayControls(bool locked, bool hasCustomPose, bool gameplayMode);
    void SetDragging(bool dragging);
    void ShowTransientStatus(const std::string& message, bool autoClear = true);
    void RefreshLayoutSettings();
    void RestartStatusAutoClear();
    void HideKeyboard();

  private:
    struct HeightCacheEntry
    {
        std::string text;
        float scale = 0.0f;
        float height = 0.0f;
    };

    struct VisibleRowLayout
    {
        const LiveChatRowModel* model = nullptr;
        float y = 0.0f;
        float height = 0.0f;
    };

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::shared_ptr<BSML::BSMLParser> _keyboardParser;
    std::unordered_map<std::string, HeightCacheEntry> _heightCache;
    std::unordered_map<std::string, LiveChatRowModel> _rowModelCache;
    std::unordered_set<std::string> _seenMessageKeys;
    std::array<std::unique_ptr<ChatRowView>, PooledRowCount> _rowPool;
    std::array<VisibleRowLayout, PooledRowCount> _visibleScratch;
    std::array<int, PooledRowCount> _visibleSlotIndex;
    std::array<bool, PooledRowCount> _slotClaimed;

    std::vector<Domain::LiveChatEntry> _currentMessages;
    std::string _chatDraft;
    std::string _status;
    std::string _viewerStatus;
    float _appliedTextScale = -1.0f;
    int _scrollOffset = 0;
    int _unreadWhileScrolled = 0;
    bool _parsed = false;
    bool _connected = false;
    bool _locked = false;
    bool _hasCustomPose = false;
    bool _gameplayMode = false;
    bool _statusAutoClear = false;
    bool _hasInitializedHistory = false;
    bool _controlsApplied = false;
    uint64_t _statusChangedToken = 0;
    uint64_t _resolvedTextChangedToken = 0;

    void Parsed();
    void WarmupRendering();
    void BuildFrame(UnityEngine::RectTransform* root);
    void BuildHeader(UnityEngine::RectTransform* root);
    void BuildMessageFeed(UnityEngine::RectTransform* root);
    void BuildToast(UnityEngine::RectTransform* root);
    void BuildFooter(UnityEngine::RectTransform* root);
    HMUI::ImageView* CreateHeaderIconButton(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 pos, UnityEngine::Vector2 size, UnityEngine::Sprite* sprite, std::string_view hint, std::function<void()> onClick);
    HMUI::ImageView* CreateFooterIconButton(UnityEngine::RectTransform* parent, std::string_view name, UnityEngine::Vector2 pos, UnityEngine::Vector2 size, UnityEngine::Sprite* sprite, std::string_view hint, HMUI::ImageView*& outIcon, std::function<void()> onClick);
    void RebuildMessages();
    const LiveChatRowModel& GetOrBuildRowModel(const Domain::LiveChatEntry& entry, const std::string& localPlayerId);
    void RenderVisibleRows(bool animateNew);
    void ScrollBy(int delta);
    void JumpToLatest();
    void ClampScrollOffset();
    void UpdateScrollControls(bool canScrollUp);
    void UpdateChromeForMode();
    void UpdateHeaderVisuals();
    void UpdateViewerPill();
    void UpdateSendButtonVisuals();
    void UpdateToastVisuals();
    void ApplyStatus(const std::string& value, bool autoClear);
    custom_types::Helpers::Coroutine ClearStatusAfterDelay();
    void OpenLink(const Services::LiveChatLinkTarget& target);
    float CurrentTextScale() const;
    float MessageFontSize(bool isChat) const;
    bool HasStatusLine() const;
    float MeasureRowHeight(const LiveChatRowModel& model);
    void EnsureKeyboard();
    void OpenKeyboard();
    custom_types::Helpers::Coroutine PositionKeyboardNextFrame();
    void PositionKeyboard();
    void ApplyKeyboardSizing(UnityEngine::RectTransform* rectTransform);
    void EnsureKeyboardDismissZones();
    void AddKeyboardDismissZone(UnityEngine::Transform* parent, UnityEngine::Vector2 anchoredPosition, UnityEngine::Vector2 sizeDelta);
};
