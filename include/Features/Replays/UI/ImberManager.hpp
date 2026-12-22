#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Playback/PosePlayer.hpp"
#include "Features/Replays/UI/ImberUIPositionController.hpp"
#include "Features/Replays/UI/ReplayHandPanel.hpp"
#include "Features/Replays/UI/SpectateAreaController.hpp"

#include <GlobalNamespace/PauseMenuManager.hpp>
#include <System/IDisposable.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/Vector3.hpp>
#include <Zenject/IInitializable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    ImberManager,
    System::Object,
    Zenject::IInitializable*,
    System::IDisposable*) {

    DECLARE_INSTANCE_FIELD_PRIVATE(Playback::PosePlayer*, _posePlayer);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayHandPanel*, _panel);
    DECLARE_INSTANCE_FIELD_PRIVATE(SpectateAreaController*, _spectateAreaController);
    DECLARE_INSTANCE_FIELD_PRIVATE(ImberUIPositionController*, _imberUIPositionController);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::PauseMenuManager>, _pauseMenu);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::GameObject>, _watermark);

    DECLARE_CTOR(ctor,
                 ReplayHandPanel* panel,
                 SpectateAreaController* spectateAreaController,
                 ImberUIPositionController* imberUIPositionController,
                 Playback::PosePlayer* posePlayer,
                 GlobalNamespace::PauseMenuManager* pauseMenu);

    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  private:
    void Close();
    void Exit();
    void SwapHand();
    void ChooseView(const std::string& view);
    void VisibilityChanged(bool visible);
    void CreateWatermark();

    uint64_t _closeToken = 0;
    uint64_t _exitToken = 0;
    uint64_t _swapToken = 0;
    uint64_t _previewToken = 0;
    uint64_t _chooseToken = 0;
    uint64_t _visibilityToken = 0;
};
