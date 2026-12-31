#include "Features/Replays/UI/ImberUIPositionController.hpp"

#include "Data/Private/Settings.hpp"
#include "Utils/SafePtr.hpp"

#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/Time.hpp>
#include <UnityEngine/WaitForEndOfFrame.hpp>
#include <custom-types/shared/delegate.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ImberUIPositionController);

namespace ScoreSaber::ReplaySystem::UI
{
    namespace
    {
        constexpr float TriggerThreshold = 0.5f;
        constexpr float DoubleClickSeconds = 0.75f;
    }

    void ImberUIPositionController::ctor(
        GlobalNamespace::IGamePause* gamePause,
        GlobalNamespace::PauseMenuManager* pauseMenuManager,
        ReplayHandPanel* panel)
    {
        INVOKE_CTOR();
        _gamePause = i2c::try_cast<GlobalNamespace::GamePause*>(gamePause);
        _panel = panel;
        _handTrack = UnityEngine::XR::XRNode::LeftHand;

        if (pauseMenuManager)
        {
            _pauseMenuManagerTransform = pauseMenuManager->get_transform();
            if (auto left = _pauseMenuManagerTransform->Find("MenuControllers/ControllerLeft"))
            {
                _leftController = left->GetComponent<GlobalNamespace::VRController*>();
                _menuControllerTransform = left->get_parent();
            }
            if (auto right = _pauseMenuManagerTransform->Find("MenuControllers/ControllerRight"))
            {
                _rightController = right->GetComponent<GlobalNamespace::VRController*>();
            }
            _menuWrapperTransform = _pauseMenuManagerTransform->Find("Wrapper/MenuWrapper");
            if (_menuWrapperTransform)
            {
                _vrGraphicRaycaster = _menuWrapperTransform->GetComponentInChildren<VRUIControls::VRGraphicRaycaster*>();
                if (_vrGraphicRaycaster)
                {
                    _canvas = _vrGraphicRaycaster->GetComponent<UnityEngine::Canvas*>();
                    if (_canvas)
                    {
                        _curve = _canvas->GetComponent<HMUI::CurvedCanvasSettings*>();
                    }
                }
            }
        }
    }

    GlobalNamespace::VRController* ImberUIPositionController::ActiveController()
    {
        return _handTrack == UnityEngine::XR::XRNode::LeftHand ? _leftController.ptr() : _rightController.ptr();
    }

    void ImberUIPositionController::Initialize()
    {
        SafePtr<ImberUIPositionController> self(this);
        _didPauseDelegate = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self]() {
            if (self) self->GamePause_didPauseEvent();
        }));
        _didResumeDelegate = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self]() {
            if (self) self->GamePause_didResumeEvent();
        }));

        if (_gamePause)
        {
            _gamePause->add_didPauseEvent(_didPauseDelegate.ptr());
            _gamePause->add_didResumeEvent(_didResumeDelegate.ptr());
        }
        if (_pauseMenuManagerTransform)
        {
            _pauseMenuManagerTransform->set_position({0.0f, 0.0f, -2.0f});
        }
        if (Data::Private::Settings::leftHandedReplayUI)
        {
            _handTrack = UnityEngine::XR::XRNode::RightHand;
        }
    }

    bool ImberUIPositionController::TriggerDoubleClick::Update(float triggerValue)
    {
        float now = UnityEngine::Time::get_unscaledTime();
        if (firstClickTime.has_value() && now - *firstClickTime > DoubleClickSeconds)
        {
            firstClickTime.reset();
        }

        if (triggerValue >= TriggerThreshold && !held)
        {
            held = true;
            if (firstClickTime.has_value())
            {
                firstClickTime.reset();
                return true;
            }
            firstClickTime = now;
        }
        else if (triggerValue < TriggerThreshold && held)
        {
            held = false;
        }

        return false;
    }

    void ImberUIPositionController::TriggerDoubleClick::ResetClick()
    {
        firstClickTime.reset();
    }

    void ImberUIPositionController::Tick()
    {
        if (!_panel) return;

        bool leftDoubleClicked = _leftController && _leftTrigger.Update(_leftController->get_triggerValue());
        bool rightDoubleClicked = _rightController && _rightTrigger.Update(_rightController->get_triggerValue());

        if (!_panel->Visible())
        {
            if (leftDoubleClicked)
            {
                OpenOnHand(UnityEngine::XR::XRNode::LeftHand);
            }
            else if (rightDoubleClicked)
            {
                OpenOnHand(UnityEngine::XR::XRNode::RightHand);
            }
        }
        else if ((_handTrack == UnityEngine::XR::XRNode::LeftHand && leftDoubleClicked) ||
                 (_handTrack == UnityEngine::XR::XRNode::RightHand && rightDoubleClicked))
        {
            SetVisible(false);
        }

        if (_panel->Visible() && !Data::Private::Settings::lockedReplayUIMode)
        {
            if (auto* controller = ActiveController())
            {
                FollowController(controller);
            }
        }
    }

    void ImberUIPositionController::OpenOnHand(UnityEngine::XR::XRNode hand)
    {
        _handTrack = hand;
        SetVisible(true);
    }

    void ImberUIPositionController::SetVisible(bool visible)
    {
        if (!_panel) return;
        StopFollowCoroutine();
        _leftTrigger.ResetClick();
        _rightTrigger.ResetClick();
        _panel->SetVisible(visible);
        if (visible)
        {
            MarkOpened();
            if (auto* controller = ActiveController())
            {
                if (_panel->get_isActiveAndEnabled())
                {
                    _followCoroutine = _panel->StartCoroutine(custom_types::Helpers::CoroutineHelper::New(FollowAfterLayout(controller)));
                }
                else
                {
                    FollowController(controller);
                }
            }
        }

        if (!_isPaused)
        {
            ApplyMenuControllerState(visible);
        }

        VisibilityChanged.Invoke(visible);
    }

    void ImberUIPositionController::UpdateTrackingHand(UnityEngine::XR::XRNode node)
    {
        _handTrack = node;
        _leftTrigger.ResetClick();
        _rightTrigger.ResetClick();
        if (_panel && _panel->Visible())
        {
            if (auto* controller = ActiveController())
            {
                FollowController(controller);
            }
        }
    }

    void ImberUIPositionController::SetControllerOffset(UnityEngine::Vector3 value)
    {
        if (_pauseMenuManagerTransform)
        {
            _pauseMenuManagerTransform->set_position(value);
        }
    }

    void ImberUIPositionController::GamePause_didPauseEvent()
    {
        _isPaused = true;
        if (_menuWrapperTransform) _menuWrapperTransform->get_gameObject()->SetActive(false);
        if (_curve) _curve->set_enabled(true);
        if (_canvas) _canvas->set_enabled(true);
        if (_menuWrapperTransform) _menuWrapperTransform->get_gameObject()->SetActive(true);
    }

    void ImberUIPositionController::GamePause_didResumeEvent()
    {
        _isPaused = false;
        ApplyMenuControllerState(_panel && _panel->Visible());
    }

    void ImberUIPositionController::Dispose()
    {
        StopFollowCoroutine();
        if (_gamePause)
        {
            if (_didResumeDelegate) _gamePause->remove_didResumeEvent(_didResumeDelegate.ptr());
            if (_didPauseDelegate) _gamePause->remove_didPauseEvent(_didPauseDelegate.ptr());
        }

        _didPauseDelegate.clear();
        _didResumeDelegate.clear();
    }

    void ImberUIPositionController::ApplyMenuControllerState(bool panelVisible)
    {
        if (_curve) _curve->set_enabled(!panelVisible);
        if (_canvas) _canvas->set_enabled(!panelVisible);
        if (_menuWrapperTransform) _menuWrapperTransform->get_gameObject()->SetActive(panelVisible);
        if (_menuControllerTransform) _menuControllerTransform->get_gameObject()->SetActive(panelVisible);
        if (_vrGraphicRaycaster) _vrGraphicRaycaster->set_enabled(panelVisible);
    }

    void ImberUIPositionController::StopFollowCoroutine()
    {
        if (_followCoroutine && _panel)
        {
            _panel->StopCoroutine(_followCoroutine);
        }
        _followCoroutine = nullptr;
    }

    void ImberUIPositionController::FollowController(GlobalNamespace::VRController* controller)
    {
        if (!controller || !_panel) return;
        auto* screenTransform = _panel->ScreenTransform();
        if (!screenTransform) return;

        UnityEngine::Vector3 offset = _handTrack == UnityEngine::XR::XRNode::LeftHand
            ? UnityEngine::Vector3{0.3f, 0.2f, 0.25f}
            : UnityEngine::Vector3{-0.3f, 0.2f, 0.25f};
        auto ctrlTransform = controller->get_transform();
        screenTransform->SetLocalPositionAndRotation(ctrlTransform->TransformPoint(offset), ctrlTransform->get_rotation());
    }

    void ImberUIPositionController::MarkOpened()
    {
        if (Data::Private::Settings::hasOpenedReplayUI) return;
        Data::Private::Settings::hasOpenedReplayUI = true;
        Data::Private::Settings::SaveSettings();
    }

    custom_types::Helpers::Coroutine ImberUIPositionController::FollowAfterLayout(GlobalNamespace::VRController* controller)
    {
        SafePtr<ImberUIPositionController> self(this);
        SafePtrUnity<GlobalNamespace::VRController> ctrlSafe(controller);
        for (int i = 0; i < 5; ++i)
        {
            co_yield reinterpret_cast<System::Collections::IEnumerator*>(UnityEngine::WaitForEndOfFrame::New_ctor());
        }

        if (!self) co_return;
        self->_followCoroutine = nullptr;
        if (self->_panel && self->_panel->Visible() && ctrlSafe)
        {
            self->FollowController(ctrlSafe.ptr());
        }
    }
}
