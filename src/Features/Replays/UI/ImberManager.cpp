#include "Features/Replays/UI/ImberManager.hpp"

#include "Data/Private/Settings.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/SafePtr.hpp"

#include <HMUI/CurvedCanvasSettings.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/XR/XRNode.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ImberManager);

namespace ScoreSaber::ReplaySystem::UI
{
    void ImberManager::ctor(
        ReplayHandPanel* panel,
        SpectateAreaController* spectateAreaController,
        ImberUIPositionController* imberUIPositionController,
        Playback::PosePlayer* posePlayer,
        GlobalNamespace::PauseMenuManager* pauseMenu)
    {
        INVOKE_CTOR();
        _panel = panel;
        _spectateAreaController = spectateAreaController;
        _imberUIPositionController = imberUIPositionController;
        _posePlayer = posePlayer;
        _pauseMenu = pauseMenu;
    }

    void ImberManager::Initialize()
    {
        SafePtr<ImberManager> self(this);
        if (_panel)
        {
            _closeToken = _panel->CloseRequested.Add([self]() {
                if (self) self->Close();
            });
            _exitToken = _panel->ExitRequested.Add([self]() {
                if (self) self->Exit();
            });
            _swapToken = _panel->SwapHandRequested.Add([self]() {
                if (self) self->SwapHand();
            });
            _previewToken = _panel->ViewPreviewed.Add([self](const std::string& view) {
                if (self && self->_spectateAreaController) self->_spectateAreaController->AnimateTo(StringW(view));
            });
            _chooseToken = _panel->ViewChosen.Add([self](const std::string& view) {
                if (self) self->ChooseView(view);
            });
        }
        if (_imberUIPositionController)
        {
            _visibilityToken = _imberUIPositionController->VisibilityChanged.Add([self](bool visible) {
                if (self) self->VisibilityChanged(visible);
            });
        }
        if (_spectateAreaController)
        {
            _spectateAreaController->DidUpdatePlayerSpectatorPose = [self](UnityEngine::Vector3 pos, UnityEngine::Quaternion) {
                if (!self) return;
                if (self->_imberUIPositionController) self->_imberUIPositionController->SetControllerOffset(pos);
                if (self->_posePlayer) self->_posePlayer->SetSpectatorOffset(pos);
            };
        }
        if (!Data::Private::Settings::hasOpenedReplayUI)
        {
            CreateWatermark();
        }
    }

    void ImberManager::Close()
    {
        if (_imberUIPositionController) _imberUIPositionController->SetVisible(false);
    }

    void ImberManager::Exit()
    {
        if (_imberUIPositionController) _imberUIPositionController->SetVisible(false);
        if (_pauseMenu) _pauseMenu->MenuButtonPressed();
    }

    void ImberManager::SwapHand()
    {
        auto currentHand = _imberUIPositionController
            ? _imberUIPositionController->TrackingHand()
            : (Data::Private::Settings::leftHandedReplayUI ? UnityEngine::XR::XRNode::RightHand : UnityEngine::XR::XRNode::LeftHand);
        auto nextHand = currentHand == UnityEngine::XR::XRNode::LeftHand
            ? UnityEngine::XR::XRNode::RightHand
            : UnityEngine::XR::XRNode::LeftHand;
        Data::Private::Settings::leftHandedReplayUI = nextHand == UnityEngine::XR::XRNode::RightHand;
        Data::Private::Settings::SaveSettings();
        if (_imberUIPositionController)
        {
            _imberUIPositionController->UpdateTrackingHand(nextHand);
        }
    }

    void ImberManager::ChooseView(const std::string& view)
    {
        if (_spectateAreaController)
        {
            _spectateAreaController->JumpToCallback(StringW(view));
            _spectateAreaController->Dismiss();
        }
    }

    void ImberManager::VisibilityChanged(bool visible)
    {
        if (!visible)
        {
            if (_spectateAreaController) _spectateAreaController->Dismiss();
        }
        else if (_watermark)
        {
            UnityEngine::Object::Destroy(_watermark.ptr());
            _watermark = nullptr;
        }
    }

    void ImberManager::Dispose()
    {
        if (_panel)
        {
            if (_closeToken != 0) _panel->CloseRequested.Remove(_closeToken);
            if (_exitToken != 0) _panel->ExitRequested.Remove(_exitToken);
            if (_swapToken != 0) _panel->SwapHandRequested.Remove(_swapToken);
            if (_previewToken != 0) _panel->ViewPreviewed.Remove(_previewToken);
            if (_chooseToken != 0) _panel->ViewChosen.Remove(_chooseToken);
        }
        if (_imberUIPositionController && _visibilityToken != 0)
        {
            _imberUIPositionController->VisibilityChanged.Remove(_visibilityToken);
        }
        if (_spectateAreaController)
        {
            _spectateAreaController->DidUpdatePlayerSpectatorPose = nullptr;
        }
        if (_watermark)
        {
            UnityEngine::Object::Destroy(_watermark.ptr());
            _watermark = nullptr;
        }
    }

    void ImberManager::CreateWatermark()
    {
        _watermark = UnityEngine::GameObject::New_ctor("Replay Prompt");
        auto t = _watermark->get_transform();
        t->set_localScale({0.05f, 0.05f, 0.05f});
        t->set_position({0.0f, 0.025f, -0.8f});
        t->set_rotation(UnityEngine::Quaternion::Euler({90.0f, 0.0f, 0.0f}));

        auto* canvas = _watermark->AddComponent<UnityEngine::Canvas*>();
        if (auto* rect = canvas->get_gameObject()->GetComponent<UnityEngine::RectTransform*>())
        {
            rect->set_sizeDelta({100.0f, 50.0f});
            auto* curved = _watermark->AddComponent<HMUI::CurvedCanvasSettings*>();
            curved->SetRadius(0.0f);

            auto* text = Features::Leaderboards::UI::UIElements::CreateText(rect, "PromptText", {0.0f, 0.0f}, {100.0f, 20.0f}, 4.0f, TMPro::TextAlignmentOptions::Center);
            text->set_text("Double click either trigger to open the replay controls");
            text->set_color({0.95f, 0.95f, 0.95f, 1.0f});
        }
    }
}
