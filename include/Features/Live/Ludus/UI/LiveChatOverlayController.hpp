#pragma once
#include "Utils/SafePtr.hpp"
#include <System/Object.hpp>

#include "Core/Configuration/SettingsService.hpp"
#include "Features/Live/Compete/Services/CompeteGameplayState.hpp"
#include "Features/Live/Ludus/Domain/LiveChatEntry.hpp"
#include "Features/Live/Ludus/Services/LudusSessionService.hpp"
#include "Features/Live/Ludus/UI/LiveChatFloatingViewController.hpp"

#include <System/IDisposable.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Events/UnityAction_1.hpp>
#include <UnityEngine/Events/UnityAction_2.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/SceneManagement/LoadSceneMode.hpp>
#include <UnityEngine/SceneManagement/Scene.hpp>
#include <UnityEngine/Vector3.hpp>
#include <VRUIControls/VRGraphicRaycaster.hpp>
#include <Zenject/IInitializable.hpp>
#include <Zenject/ITickable.hpp>
#include <bsml/shared/BSML/FloatingScreen/FloatingScreen.hpp>
#include <custom-types/shared/macros.hpp>

#include <climits>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Live::Ludus::UI,
    LiveChatOverlayController,
    System::Object,
    Zenject::IInitializable*,
    Zenject::ITickable*,
    System::IDisposable*) {

    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(Services::LudusSessionService*, _ludusSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Compete::Services::CompeteGameplayState*, _competeGameplayState);
    DECLARE_INSTANCE_FIELD_PRIVATE(LiveChatFloatingViewController*, _viewController);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::FloatingScreen*, _screen);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::Canvas*, _canvas);
    DECLARE_INSTANCE_FIELD_PRIVATE(VRUIControls::VRGraphicRaycaster*, _raycaster);

    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Tick, &::Zenject::ITickable::Tick);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

    DECLARE_CTOR(ctor,
                 Core::Configuration::SettingsService* settings,
                 Services::LudusSessionService* ludusSession,
                 Compete::Services::CompeteGameplayState* competeGameplayState,
                 LiveChatFloatingViewController* viewController);

  public:
    static UnityEngine::Vector3 DefaultPosition();
    static UnityEngine::Quaternion DefaultRotation();

    void ToggleLock();
    void ResetPose();

  private:
    SafePtr<UnityEngine::Events::UnityAction_2<UnityEngine::SceneManagement::Scene, UnityEngine::SceneManagement::LoadSceneMode>> _sceneLoadedAction;
    SafePtr<UnityEngine::Events::UnityAction_1<UnityEngine::SceneManagement::Scene>> _sceneUnloadedAction;
    UnityEngine::Vector3 _baseScale = {1.0f, 1.0f, 1.0f};
    float _appliedOverlayScale = -1.0f;
    std::vector<Domain::LiveChatEntry> _pendingMessages;
    std::string _pendingStatus;
    int _pendingViewerCount = INT_MIN;
    bool _hasChatMessages = false;
    bool _visible = false;
    bool _gameplaySceneActive = false;
    bool _lastLiveGameplayActive = false;
    bool _messagesDirty = false;
    bool _statusDirty = false;
    bool _viewerCountDirty = false;
    bool _connectionState = false;
    uint64_t _chatMessagesChangedToken = 0;
    uint64_t _statusChangedToken = 0;
    uint64_t _viewerListUpdatedToken = 0;
    uint64_t _playerFollowRequestedToken = 0;
    uint64_t _lockToggledToken = 0;
    uint64_t _resetPoseToken = 0;

    void OnHandleGrabbed(BSML::FloatingScreen*, const BSML::FloatingScreenHandleEventArgs&);
    void OnHandleReleased(BSML::FloatingScreen*, const BSML::FloatingScreenHandleEventArgs&);
    void RefreshSceneState();
    void OnChatMessagesChanged(const std::vector<Domain::LiveChatEntry>& messages);
    void OnStatusChanged(const std::string& status);
    void StoreMessages(const std::vector<Domain::LiveChatEntry>& messages);
    void StoreViewerCount(int viewerCount);
    void FlushViewStateIfVisible();
    void ApplyOverlayScale(bool force);
    void ApplyVisibility(bool force = false);
    bool ShouldShowOverlay() const;
    std::pair<UnityEngine::Vector3, UnityEngine::Quaternion> InitialPose() const;
    void ApplyHandleState();
    void StyleFloatingScreenHandle();
};
