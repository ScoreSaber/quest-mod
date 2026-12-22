#pragma once
#include <System/Object.hpp>

#include "Features/Live/Compete/Services/CompeteGameplayState.hpp"
#include "Features/Replays/PendingReplayLaunchService.hpp"
#include "Features/Replays/Recorders/MainRecorder.hpp"
#include "Utils/DelegateUtils.hpp"

#include <GlobalNamespace/AudioTimeSyncController.hpp>
#include <GlobalNamespace/GameplayCoreSceneSetupData.hpp>
#include <GlobalNamespace/IReturnToMenuController.hpp>
#include <GlobalNamespace/PauseController.hpp>
#include <GlobalNamespace/PauseMenuManager.hpp>
#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ModalView.hpp>
#include <System/IDisposable.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UI/Button.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/IInitializable.hpp>
#include <bsml/shared/BSML/FloatingScreen/FloatingScreen.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/coroutine.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::UI, PauseMenuLayoutSyncHook, UnityEngine::MonoBehaviour)
{
    DECLARE_INSTANCE_METHOD(void, OnEnable);
    DECLARE_CTOR(ctor);

  public:
    std::function<void()> OnSynced;

  private:
    custom_types::Helpers::Coroutine SyncAfterFrame();
};

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    PauseMenuReplayController,
    System::Object,
    Zenject::IInitializable*,
    System::IDisposable*)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Recorders::MainRecorder*, _recorder);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::GameplayCoreSceneSetupData*, _gameplayCoreSceneSetupData);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::PendingReplayLaunchService*, _pendingReplayLaunchService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Live::Compete::Services::CompeteGameplayState*, _competeGameplayState);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::PauseController>, _pauseController);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::PauseMenuManager>, _pauseMenuManager);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::IReturnToMenuController*, _returnToMenuController);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::AudioTimeSyncController>, _audioTimeSyncController);

    DECLARE_INSTANCE_FIELD(UnityW<HMUI::ModalView>, _confirmModal);
    DECLARE_INSTANCE_FIELD(UnityW<HMUI::CurvedTextMeshPro>, _confirmBodyText);

    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _menuRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _levelBarRect);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _buttonsRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _templateButtonRect);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::GameObject>, _watchRowObject);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _watchRowRect);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::UI::Button>, _watchButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<UnityEngine::RectTransform>, _watchButtonRect);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<BSML::FloatingScreen>, _modalScreen);

    DECLARE_CTOR(
        ctor,
        ScoreSaber::ReplaySystem::Recorders::MainRecorder* recorder,
        GlobalNamespace::GameplayCoreSceneSetupData* gameplayCoreSceneSetupData,
        ScoreSaber::ReplaySystem::PendingReplayLaunchService* pendingReplayLaunchService,
        ScoreSaber::Features::Live::Compete::Services::CompeteGameplayState* competeGameplayState,
        Zenject::DiContainer* container);

    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

    DECLARE_INSTANCE_METHOD(void, HandleDidPause);
    DECLARE_INSTANCE_METHOD(void, HandleDidResume);
    DECLARE_INSTANCE_METHOD(void, HandlePauseAction);
    DECLARE_INSTANCE_METHOD(void, OnWatchButtonClicked);
    DECLARE_INSTANCE_METHOD(void, CancelClicked);
    DECLARE_INSTANCE_METHOD(void, ConfirmClicked);

  private:
    std::shared_ptr<BSML::BSMLParser> _parser;
    DelegateUtils::DelegateW<System::Action> _didPauseDelegate;
    DelegateUtils::DelegateW<System::Action> _didResumeDelegate;
    DelegateUtils::DelegateW<System::Action> _continueDelegate;
    DelegateUtils::DelegateW<System::Action> _restartDelegate;
    DelegateUtils::DelegateW<System::Action> _menuDelegate;
    DelegateUtils::DelegateW<System::Action> _blockerClickedDelegate;

    bool _watchButtonHasNativeClickSound = false;
    float _pausedSongTime = 0.0f;
    bool _confirmVisible = false;
    bool _launching = false;

    bool CanWatchCurrentReplay() const;
    void BuildWatchButton();
    void SyncWatchButtonLayout();
    void EnsureConfirmModalCreated();
    void ShowConfirmation();
    void PositionModalScreen();
    void HideConfirmation(bool restorePauseMenu);
    void ConfirmWatchReplay();
    void UpdateWatchButtonVisuals();
};
