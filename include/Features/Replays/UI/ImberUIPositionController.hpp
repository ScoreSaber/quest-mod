#pragma once
#include "Utils/SafePtr.hpp"
#include <System/Object.hpp>

#include "Features/Replays/UI/ReplayHandPanel.hpp"
#include "Utils/Event.hpp"

#include <GlobalNamespace/GamePause.hpp>
#include <GlobalNamespace/IGamePause.hpp>
#include <GlobalNamespace/PauseMenuManager.hpp>
#include <GlobalNamespace/VRController.hpp>
#include <HMUI/CurvedCanvasSettings.hpp>
#include <System/Action.hpp>
#include <System/IDisposable.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Coroutine.hpp>
#include <UnityEngine/Transform.hpp>
#include <UnityEngine/Vector3.hpp>
#include <UnityEngine/XR/XRNode.hpp>
#include <VRUIControls/VRGraphicRaycaster.hpp>
#include <Zenject/IInitializable.hpp>
#include <Zenject/ITickable.hpp>
#include <custom-types/shared/coroutine.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <optional>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    ImberUIPositionController,
    System::Object,
    Zenject::IInitializable*,
    Zenject::ITickable*,
    System::IDisposable*) {

    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::GamePause*, _gamePause);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayHandPanel*, _panel);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::VRController>, _leftController);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::VRController>, _rightController);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<VRUIControls::VRGraphicRaycaster>, _vrGraphicRaycaster);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::Transform>, _menuControllerTransform);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::Transform>, _menuWrapperTransform);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::Transform>, _pauseMenuManagerTransform);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<HMUI::CurvedCanvasSettings>, _curve);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::Canvas>, _canvas);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::Coroutine*, _followCoroutine);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::XR::XRNode, _handTrack);
    DECLARE_INSTANCE_FIELD_PRIVATE(bool, _isPaused);

    DECLARE_CTOR(ctor,
                 GlobalNamespace::IGamePause* gamePause,
                 GlobalNamespace::PauseMenuManager* pauseMenuManager,
                 ReplayHandPanel* panel);

    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Tick, &::Zenject::ITickable::Tick);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);
    DECLARE_INSTANCE_METHOD(void, GamePause_didPauseEvent);
    DECLARE_INSTANCE_METHOD(void, GamePause_didResumeEvent);

  public:
    Utils::Event<bool> VisibilityChanged;

    UnityEngine::XR::XRNode TrackingHand() const { return _handTrack; }
    void SetVisible(bool visible);
    void UpdateTrackingHand(UnityEngine::XR::XRNode node);
    void SetControllerOffset(UnityEngine::Vector3 value);

  private:
    struct TriggerDoubleClick
    {
        bool held = false;
        std::optional<float> firstClickTime;

        bool Update(float triggerValue);
        void ResetClick();
    };

    GlobalNamespace::VRController* ActiveController();
    void OpenOnHand(UnityEngine::XR::XRNode hand);
    void ApplyMenuControllerState(bool panelVisible);
    void StopFollowCoroutine();
    void FollowController(GlobalNamespace::VRController* controller);
    void MarkOpened();
    custom_types::Helpers::Coroutine FollowAfterLayout(GlobalNamespace::VRController* controller);

    SafePtr<System::Action> _didPauseDelegate;
    SafePtr<System::Action> _didResumeDelegate;
    TriggerDoubleClick _leftTrigger;
    TriggerDoubleClick _rightTrigger;
};
