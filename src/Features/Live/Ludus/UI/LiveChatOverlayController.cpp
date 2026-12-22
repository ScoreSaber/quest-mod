#include "Utils/SafePtr.hpp"
#include "Features/Live/Ludus/UI/LiveChatOverlayController.hpp"

#include "logging.hpp"

#include <HMUI/ViewController.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Renderer.hpp>
#include <UnityEngine/SceneManagement/SceneManager.hpp>
#include <custom-types/shared/delegate.hpp>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::Features::Live::Ludus::UI, LiveChatOverlayController);

namespace ScoreSaber::Features::Live::Ludus::UI
{
    namespace
    {
        bool IsValidVector(UnityEngine::Vector3 value)
        {
            return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
        }

        bool HasChatMessages(const std::vector<Domain::LiveChatEntry>& messages)
        {
            for (auto it = messages.rbegin(); it != messages.rend(); ++it)
            {
                if (it->IsChat())
                {
                    return true;
                }
            }
            return false;
        }
    }

    UnityEngine::Vector3 LiveChatOverlayController::DefaultPosition()
    {
        return {0.0f, 3.55f, 2.65f};
    }

    UnityEngine::Quaternion LiveChatOverlayController::DefaultRotation()
    {
        return UnityEngine::Quaternion::Euler({330.0f, 0.0f, 0.0f});
    }

    void LiveChatOverlayController::ctor(
        Core::Configuration::SettingsService* settings,
        Services::LudusSessionService* ludusSession,
        Compete::Services::CompeteGameplayState* competeGameplayState,
        LiveChatFloatingViewController* viewController)
    {
        INVOKE_CTOR();
        _settings = settings;
        _ludusSession = ludusSession;
        _competeGameplayState = competeGameplayState;
        _viewController = viewController;
    }

    void LiveChatOverlayController::Initialize()
    {
        auto [position, rotation] = InitialPose();
        _screen = BSML::FloatingScreen::CreateFloatingScreen(
            {LiveChatFloatingViewController::ChatWidth, LiveChatFloatingViewController::ChatHeight},
            true,
            position,
            rotation);
        _screen->set_name("ScoreSaber Live Chat Overlay");
        UnityEngine::Object::DontDestroyOnLoad(_screen->get_gameObject());
        _canvas = _screen->GetComponent<UnityEngine::Canvas*>();
        if (_canvas)
        {
            _canvas->set_sortingOrder(33);
        }
        _raycaster = _screen->GetComponent<VRUIControls::VRGraphicRaycaster*>();
        _baseScale = _screen->get_transform()->get_localScale();

        _screen->HandleGrabbed += {&LiveChatOverlayController::OnHandleGrabbed, this};
        _screen->HandleReleased += {&LiveChatOverlayController::OnHandleReleased, this};

        _gameplaySceneActive = UnityEngine::SceneManagement::SceneManager::GetSceneByName("GameCore").get_isLoaded();
        _lastLiveGameplayActive = _competeGameplayState && _competeGameplayState->IsLiveGameplayActive();

        SafePtr<LiveChatOverlayController> self(this);
        _sceneLoadedAction = custom_types::MakeDelegate<UnityEngine::Events::UnityAction_2<UnityEngine::SceneManagement::Scene, UnityEngine::SceneManagement::LoadSceneMode>*>(
            std::function<void(UnityEngine::SceneManagement::Scene, UnityEngine::SceneManagement::LoadSceneMode)>([self](auto, auto) {
                if (self) self->RefreshSceneState();
            }));
        _sceneUnloadedAction = custom_types::MakeDelegate<UnityEngine::Events::UnityAction_1<UnityEngine::SceneManagement::Scene>*>(
            std::function<void(UnityEngine::SceneManagement::Scene)>([self](auto) {
                if (self) self->RefreshSceneState();
            }));
        UnityEngine::SceneManagement::SceneManager::add_sceneLoaded(_sceneLoadedAction.ptr());
        UnityEngine::SceneManagement::SceneManager::add_sceneUnloaded(_sceneUnloadedAction.ptr());

        _lockToggledToken = _viewController->LockToggled.Add([this]() { ToggleLock(); });
        _resetPoseToken = _viewController->ResetPoseRequested.Add([this]() { ResetPose(); });

        ApplyOverlayScale(true);

        _screen->SetRootViewController(_viewController, HMUI::ViewController::AnimationType::None);
        _connectionState = _ludusSession->IsConnectedToLudus();
        _viewController->SetConnectionState(_connectionState);
        _viewController->SetOverlayControls(_settings->LiveChatOverlayLocked(), _settings->HasCustomLiveChatOverlayPose(), _gameplaySceneActive);
        UnityEngine::Canvas::ForceUpdateCanvases();

        _chatMessagesChangedToken = _ludusSession->ChatMessagesChanged.Add([this](const std::vector<Domain::LiveChatEntry>& messages) {
            OnChatMessagesChanged(messages);
        });
        _statusChangedToken = _ludusSession->StatusChanged.Add([this](const std::string& status) {
            OnStatusChanged(status);
        });
        _viewerListUpdatedToken = _ludusSession->ViewerListUpdated.Add([this](const std::vector<::ScoreSaber::Live::V1::LiveRoomViewerState>& viewers) {
            StoreViewerCount(static_cast<int>(viewers.size()));
        });
        _playerFollowRequestedToken = _ludusSession->PlayerFollowRequested.Add([this](int viewerCount) {
            StoreViewerCount(viewerCount);
        });

        StoreMessages(_ludusSession->CurrentChatMessages());
        StoreViewerCount(_ludusSession->CurrentViewerCount());
        INFO("Live chat overlay initialized and pre-warmed. enabled={} connected={}", _settings->LiveChatOverlayEnabled(), _ludusSession->IsConnectedToLudus());
        ApplyVisibility(true);
    }

    void LiveChatOverlayController::Tick()
    {
        if (_gameplaySceneActive)
        {
            bool liveGameplayActive = _competeGameplayState && _competeGameplayState->IsLiveGameplayActive();
            if (liveGameplayActive != _lastLiveGameplayActive)
            {
                _lastLiveGameplayActive = liveGameplayActive;
                ApplyVisibility();
            }
            FlushViewStateIfVisible();
            return;
        }

        ApplyOverlayScale(false);
        ApplyVisibility();
        if (!_visible)
        {
            return;
        }

        _viewController->RefreshLayoutSettings();
        bool connected = _ludusSession->IsConnectedToLudus();
        if (connected != _connectionState)
        {
            _connectionState = connected;
            _viewController->SetConnectionState(connected);
        }

        StoreViewerCount(_ludusSession->CurrentViewerCount());
        FlushViewStateIfVisible();
    }

    void LiveChatOverlayController::Dispose()
    {
        if (_sceneLoadedAction)
        {
            UnityEngine::SceneManagement::SceneManager::remove_sceneLoaded(_sceneLoadedAction.ptr());
            _sceneLoadedAction = nullptr;
        }
        if (_sceneUnloadedAction)
        {
            UnityEngine::SceneManagement::SceneManager::remove_sceneUnloaded(_sceneUnloadedAction.ptr());
            _sceneUnloadedAction = nullptr;
        }
        if (_ludusSession)
        {
            _ludusSession->ChatMessagesChanged.Remove(_chatMessagesChangedToken);
            _ludusSession->StatusChanged.Remove(_statusChangedToken);
            _ludusSession->ViewerListUpdated.Remove(_viewerListUpdatedToken);
            _ludusSession->PlayerFollowRequested.Remove(_playerFollowRequestedToken);
        }
        if (_viewController)
        {
            _viewController->LockToggled.Remove(_lockToggledToken);
            _viewController->ResetPoseRequested.Remove(_resetPoseToken);
        }
        if (_screen)
        {
            _screen->HandleGrabbed -= {&LiveChatOverlayController::OnHandleGrabbed, this};
            _screen->HandleReleased -= {&LiveChatOverlayController::OnHandleReleased, this};
            if (UnityW<BSML::FloatingScreen> screen(_screen); screen)
            {
                if (auto go = screen->get_gameObject())
                {
                    UnityEngine::Object::Destroy(go);
                }
            }
            _screen = nullptr;
        }
    }

    void LiveChatOverlayController::ToggleLock()
    {
        bool nextLocked = !_settings->LiveChatOverlayLocked();
        _settings->SetLiveChatOverlayLocked(nextLocked);
        _settings->Save();
        ApplyHandleState();
        _viewController->SetOverlayControls(nextLocked, _settings->HasCustomLiveChatOverlayPose(), _gameplaySceneActive);
        _viewController->ShowTransientStatus(nextLocked ? "Chat locked in place" : "Chat unlocked - drag anywhere to move");
    }

    void LiveChatOverlayController::ResetPose()
    {
        if (!_screen)
        {
            return;
        }
        auto pos = DefaultPosition();
        auto rot = DefaultRotation();
        _screen->set_ScreenPosition(pos);
        _screen->set_ScreenRotation(rot);

        _settings->ClearCustomLiveChatOverlayPose(pos, rot.get_eulerAngles());
        _settings->Save();
        _viewController->SetOverlayControls(_settings->LiveChatOverlayLocked(), false, _gameplaySceneActive);
        _viewController->ShowTransientStatus("Chat position reset");
    }

    void LiveChatOverlayController::OnHandleGrabbed(BSML::FloatingScreen*, const BSML::FloatingScreenHandleEventArgs&)
    {
        if (_viewController)
        {
            _viewController->SetDragging(true);
        }
    }

    void LiveChatOverlayController::OnHandleReleased(BSML::FloatingScreen*, const BSML::FloatingScreenHandleEventArgs&)
    {
        if (_viewController)
        {
            _viewController->SetDragging(false);
        }
        if (!_screen)
        {
            return;
        }
        auto pos = _screen->get_ScreenPosition();
        auto rot = _screen->get_ScreenRotation().get_eulerAngles();
        if (!IsValidVector(pos) || !IsValidVector(rot))
        {
            return;
        }

        _settings->SetCustomLiveChatOverlayPose(pos, rot);
        _settings->Save();
        _viewController->SetOverlayControls(_settings->LiveChatOverlayLocked(), true, _gameplaySceneActive);
    }

    void LiveChatOverlayController::RefreshSceneState()
    {
        bool gameplayActive = UnityEngine::SceneManagement::SceneManager::GetSceneByName("GameCore").get_isLoaded();
        if (_gameplaySceneActive == gameplayActive)
        {
            return;
        }
        _gameplaySceneActive = gameplayActive;
        _lastLiveGameplayActive = _competeGameplayState && _competeGameplayState->IsLiveGameplayActive();
        if (_raycaster)
        {
            _raycaster->set_enabled(_visible && !_gameplaySceneActive);
        }
        ApplyHandleState();
        _viewController->SetOverlayControls(_settings->LiveChatOverlayLocked(), _settings->HasCustomLiveChatOverlayPose(), _gameplaySceneActive);
        ApplyVisibility();
    }

    void LiveChatOverlayController::OnChatMessagesChanged(const std::vector<Domain::LiveChatEntry>& messages)
    {
        StoreMessages(messages);
        ApplyVisibility();
    }

    void LiveChatOverlayController::OnStatusChanged(const std::string& status)
    {
        if (_pendingStatus == status)
        {
            return;
        }
        _pendingStatus = status;
        _statusDirty = true;
        FlushViewStateIfVisible();
    }

    void LiveChatOverlayController::StoreMessages(const std::vector<Domain::LiveChatEntry>& messages)
    {
        _pendingMessages = messages;
        _hasChatMessages = HasChatMessages(_pendingMessages);
        _messagesDirty = true;
        FlushViewStateIfVisible();
    }

    void LiveChatOverlayController::StoreViewerCount(int viewerCount)
    {
        int nextViewerCount = _ludusSession->IsInPublicPresence() ? viewerCount : -1;
        if (_pendingViewerCount == nextViewerCount)
        {
            return;
        }
        _pendingViewerCount = nextViewerCount;
        _viewerCountDirty = true;
        FlushViewStateIfVisible();
    }

    void LiveChatOverlayController::FlushViewStateIfVisible()
    {
        if (!_visible || (!_messagesDirty && !_statusDirty && !_viewerCountDirty))
        {
            return;
        }
        _viewController->ApplyState(
            _pendingMessages, _messagesDirty,
            _pendingStatus, _statusDirty,
            _pendingViewerCount, _viewerCountDirty);
        _messagesDirty = false;
        _statusDirty = false;
        _viewerCountDirty = false;
    }

    void LiveChatOverlayController::ApplyOverlayScale(bool force)
    {
        if (!_screen)
        {
            return;
        }
        float nextScale = std::clamp(_settings->LiveChatOverlayScale(), 0.85f, 1.75f);
        if (!force && std::abs(_appliedOverlayScale - nextScale) < 0.001f)
        {
            return;
        }
        _appliedOverlayScale = nextScale;
        _screen->get_transform()->set_localScale({_baseScale.x * nextScale, _baseScale.y * nextScale, _baseScale.z * nextScale});
    }

    void LiveChatOverlayController::ApplyVisibility(bool force)
    {
        bool shouldShow = ShouldShowOverlay();
        if (!_screen || !_canvas || (!force && _visible == shouldShow))
        {
            return;
        }

        _visible = shouldShow;
        if (_visible)
        {
            _viewController->SetConnectionState(_ludusSession->IsConnectedToLudus());
            _viewController->SetOverlayControls(_settings->LiveChatOverlayLocked(), _settings->HasCustomLiveChatOverlayPose(), _gameplaySceneActive);
            FlushViewStateIfVisible();
            _canvas->set_enabled(true);
            if (_raycaster)
            {
                _raycaster->set_enabled(!_gameplaySceneActive);
            }
            ApplyHandleState();
            _viewController->RestartStatusAutoClear();
            return;
        }

        _viewController->HideKeyboard();
        _canvas->set_enabled(false);
        if (_raycaster)
        {
            _raycaster->set_enabled(false);
        }
        ApplyHandleState();
    }

    bool LiveChatOverlayController::ShouldShowOverlay() const
    {
        if (!_settings->LiveChatOverlayEnabled())
        {
            return false;
        }
        if (_competeGameplayState && _competeGameplayState->IsLiveGameplayActive())
        {
            return false;
        }
        if (_ludusSession->IsInTournamentRoom())
        {
            return !_gameplaySceneActive;
        }
        if (!_settings->LiveChatOverlayAlwaysShow() && !_hasChatMessages)
        {
            return false;
        }
        return !_gameplaySceneActive || _settings->LiveChatOverlayGameplayEnabled();
    }

    std::pair<UnityEngine::Vector3, UnityEngine::Quaternion> LiveChatOverlayController::InitialPose() const
    {
        if (!_settings->HasCustomLiveChatOverlayPose())
        {
            return {DefaultPosition(), DefaultRotation()};
        }
        auto position = _settings->LiveChatOverlayPos();
        auto rotation = _settings->LiveChatOverlayRot();
        float sqrMag = position.x * position.x + position.y * position.y + position.z * position.z;
        if (!IsValidVector(position) || !IsValidVector(rotation) || sqrMag > 144.0f)
        {
            return {DefaultPosition(), DefaultRotation()};
        }
        return {position, UnityEngine::Quaternion::Euler(rotation)};
    }

    void LiveChatOverlayController::ApplyHandleState()
    {
        if (!_screen)
        {
            return;
        }
        bool canDrag = _visible && !_settings->LiveChatOverlayLocked() && !_gameplaySceneActive;
        _screen->set_ShowHandle(canDrag);
        if (canDrag)
        {
            StyleFloatingScreenHandle();
        }
    }

    void LiveChatOverlayController::StyleFloatingScreenHandle()
    {
        if (!_screen || !_screen->handle)
        {
            return;
        }
        auto handleTransform = _screen->handle->get_transform();
        handleTransform->set_localScale({LiveChatFloatingViewController::ChatWidth + 4.0f, LiveChatFloatingViewController::ChatHeight + 4.0f, 2.0f});
        handleTransform->set_localPosition({0.0f, 0.0f, 1.5f});
        handleTransform->set_localRotation(UnityEngine::Quaternion::get_identity());

        if (auto* renderer = _screen->handle->GetComponent<UnityEngine::Renderer*>())
        {
            renderer->set_enabled(false);
        }
    }
}
