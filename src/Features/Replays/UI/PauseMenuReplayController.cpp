#include "Features/Replays/UI/PauseMenuReplayController.hpp"

#include "Core/Gameplay/ScoreSaberGameplayModifiers.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <GlobalNamespace/LevelBar.hpp>
#include <GlobalNamespace/SignalOnUIButtonClick.hpp>
#include <HMUI/CurvedTextMeshPro.hpp>
#include <System/Action.hpp>
#include <TMPro/TMP_Text.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/Events/UnityAction.hpp>
#include <UnityEngine/Matrix4x4.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/TextAnchor.hpp>
#include <UnityEngine/UI/ContentSizeFitter.hpp>
#include <UnityEngine/UI/HorizontalLayoutGroup.hpp>
#include <UnityEngine/UI/LayoutRebuilder.hpp>
#include <UnityEngine/UI/RectMask2D.hpp>
#include <UnityEngine/Vector2.hpp>
#include <UnityEngine/Vector3.hpp>
#include <bsml/shared/BSML.hpp>
#include <custom-types/shared/delegate.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, PauseMenuLayoutSyncHook);
DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, PauseMenuReplayController);

namespace ScoreSaber::ReplaySystem::UI
{
    void PauseMenuLayoutSyncHook::ctor()
    {
        INVOKE_CTOR();
    }

    void PauseMenuLayoutSyncHook::OnEnable()
    {
        if (OnSynced) OnSynced();
        StartCoroutine(custom_types::Helpers::CoroutineHelper::New(SyncAfterFrame()));
    }

    custom_types::Helpers::Coroutine PauseMenuLayoutSyncHook::SyncAfterFrame()
    {
        co_yield nullptr;
        if (OnSynced) OnSynced();
    }

    namespace
    {
        constexpr float DefaultButtonWidth = 28.0f;
        constexpr float DefaultButtonHeight = 10.0f;
        constexpr float ButtonGapAboveLevelBar = 2.5f;
        constexpr float ButtonLeftOffset = 2.5f;
        constexpr float ModalWidth = 66.0f;
        constexpr float ModalHeight = 30.0f;
        constexpr float ModalForwardOffset = 0.05f;
        constexpr int ModalSortingOrder = 35;

        bool TryGetTopLeftInRootSpace(UnityEngine::RectTransform* target, UnityEngine::RectTransform* root, UnityEngine::Vector3& topLeftLocal)
        {
            topLeftLocal = UnityEngine::Vector3::get_zero();
            if (!target || !root) return false;

            auto rect = target->get_rect();
            if (rect.get_width() <= 0.1f || rect.get_height() <= 0.1f) return false;

            UnityEngine::Vector3 localTopLeft{rect.get_xMin(), rect.get_yMax(), 0.0f};
            if (target->get_parent().ptr() == root)
            {
                auto scale = target->get_localScale();
                UnityEngine::Vector3 scaled{localTopLeft.x * scale.x, localTopLeft.y * scale.y, localTopLeft.z * scale.z};
                UnityEngine::Vector3 rotated = UnityEngine::Quaternion::op_Multiply(target->get_localRotation(), scaled);
                auto lp = target->get_localPosition();
                topLeftLocal = {lp.x + rotated.x, lp.y + rotated.y, lp.z + rotated.z};
                return true;
            }

            UnityEngine::Matrix4x4 localToRoot = UnityEngine::Matrix4x4::get_identity();
            UnityEngine::Transform* current = target;
            while (current && current != root)
            {
                auto trs = UnityEngine::Matrix4x4::TRS(current->get_localPosition(), current->get_localRotation(), current->get_localScale());
                localToRoot = UnityEngine::Matrix4x4::op_Multiply(trs, localToRoot);
                current = current->get_parent().ptr();
            }

            if (current == root)
            {
                topLeftLocal = localToRoot.MultiplyPoint3x4(localTopLeft);
                return true;
            }

            auto lossy = root->get_lossyScale();
            if (std::abs(lossy.x) <= 0.0001f || std::abs(lossy.y) <= 0.0001f || std::abs(lossy.z) <= 0.0001f)
            {
                return false;
            }

            auto corners = ArrayW<UnityEngine::Vector3>(4);
            target->GetWorldCorners(corners);
            topLeftLocal = root->InverseTransformPoint(corners[1]);
            return true;
        }

        void StripLocalizationComponents(UnityEngine::GameObject* root)
        {
            if (!root)
            {
                return;
            }

            auto behaviours = root->GetComponentsInChildren<UnityEngine::MonoBehaviour*>(true);
            if (!behaviours)
            {
                return;
            }

            for (auto* behaviour : behaviours)
            {
                if (!behaviour)
                {
                    continue;
                }

                auto* klass = il2cpp_functions::object_get_class(reinterpret_cast<Il2CppObject*>(behaviour));
                const char* typeName = klass ? il2cpp_functions::class_get_name(klass) : nullptr;
                if (typeName && std::string_view(typeName).find("LocalizedText") != std::string_view::npos)
                {
                    UnityEngine::Object::DestroyImmediate(behaviour);
                }
            }
        }

        void ConfigureButtonLabel(UnityEngine::UI::Button* button)
        {
            if (!button)
            {
                return;
            }

            auto* label = button->GetComponentInChildren<TMPro::TMP_Text*>(true);
            if (!label)
            {
                return;
            }

            std::string existing = label->get_text() ? static_cast<std::string>(label->get_text()) : "";
            std::string upper = existing;
            std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            bool uppercase = !existing.empty() && existing == upper;

            float baseFontSize = label->get_fontSize() > 0.0f ? label->get_fontSize() : 4.0f;
            label->set_text(StringW(uppercase ? "REPLAY" : "Replay"));
            label->set_enableAutoSizing(true);
            label->set_fontSizeMax(baseFontSize);
            label->set_fontSizeMin(std::max(2.2f, baseFontSize * 0.65f));
            label->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
            if (auto* curved = il2cpp_utils::try_cast<HMUI::CurvedTextMeshPro>(label).value_or(nullptr))
            {
                curved->set_enableWordWrapping(false);
            }
        }

        std::string JoinModifiers(const std::vector<std::string>& modifiers)
        {
            std::ostringstream out;
            for (size_t i = 0; i < modifiers.size(); ++i)
            {
                if (i > 0) out << ",";
                out << modifiers[i];
            }
            return out.str();
        }
    }

    void PauseMenuReplayController::ctor(
        Recorders::MainRecorder* recorder,
        GlobalNamespace::GameplayCoreSceneSetupData* gameplayCoreSceneSetupData,
        PendingReplayLaunchService* pendingReplayLaunchService,
        Features::Live::Compete::Services::CompeteGameplayState* competeGameplayState,
        Zenject::DiContainer* container)
    {
        INVOKE_CTOR();
        _recorder = recorder;
        _gameplayCoreSceneSetupData = gameplayCoreSceneSetupData;
        _pendingReplayLaunchService = pendingReplayLaunchService;
        _competeGameplayState = competeGameplayState;
        if (container)
        {
            _pauseController = container->TryResolve<GlobalNamespace::PauseController*>();
            _pauseMenuManager = container->TryResolve<GlobalNamespace::PauseMenuManager*>();
            _returnToMenuController = container->TryResolve<GlobalNamespace::IReturnToMenuController*>();
            _audioTimeSyncController = container->TryResolve<GlobalNamespace::AudioTimeSyncController*>();
        }
    }

    void PauseMenuReplayController::Initialize()
    {
        if (!_pauseController || !_pauseMenuManager || !_returnToMenuController ||
            (_competeGameplayState && _competeGameplayState->IsLiveGameplayActive()))
        {
            return;
        }

        _didPauseDelegate = {&PauseMenuReplayController::HandleDidPause, this};
        _didResumeDelegate = {&PauseMenuReplayController::HandleDidResume, this};
        _continueDelegate = {&PauseMenuReplayController::HandlePauseAction, this};
        _restartDelegate = {&PauseMenuReplayController::HandlePauseAction, this};
        _menuDelegate = {&PauseMenuReplayController::HandlePauseAction, this};

        _pauseController->add_didPauseEvent(_didPauseDelegate->ptr());
        _pauseController->add_didResumeEvent(_didResumeDelegate->ptr());
        _pauseMenuManager->add_didPressContinueButtonEvent(_continueDelegate->ptr());
        _pauseMenuManager->add_didPressRestartButtonEvent(_restartDelegate->ptr());
        _pauseMenuManager->add_didPressMenuButtonEvent(_menuDelegate->ptr());

        BuildWatchButton();
    }

    void PauseMenuReplayController::Dispose()
    {
        if (_pauseController)
        {
            if (_didPauseDelegate) _pauseController->remove_didPauseEvent(_didPauseDelegate->ptr());
            if (_didResumeDelegate) _pauseController->remove_didResumeEvent(_didResumeDelegate->ptr());
        }

        if (_pauseMenuManager)
        {
            if (_continueDelegate) _pauseMenuManager->remove_didPressContinueButtonEvent(_continueDelegate->ptr());
            if (_restartDelegate) _pauseMenuManager->remove_didPressRestartButtonEvent(_restartDelegate->ptr());
            if (_menuDelegate) _pauseMenuManager->remove_didPressMenuButtonEvent(_menuDelegate->ptr());
        }

        HideConfirmation(false);

        if (_confirmModal && _blockerClickedDelegate)
        {
            _confirmModal->remove_blockerClickedEvent(_blockerClickedDelegate->ptr());
        }

        if (_watchRowObject)
        {
            if (auto* hook = _watchRowObject->GetComponent<PauseMenuLayoutSyncHook*>())
            {
                hook->OnSynced = nullptr;
            }
            UnityEngine::Object::Destroy(_watchRowObject.ptr());
            _watchRowObject = nullptr;
            _watchRowRect = nullptr;
            _menuRoot = nullptr;
            _levelBarRect = nullptr;
            _watchButton = nullptr;
            _watchButtonRect = nullptr;
        }

        if (_modalScreen)
        {
            UnityEngine::Object::Destroy(_modalScreen->get_gameObject());
            _modalScreen = nullptr;
        }
    }

    bool PauseMenuReplayController::CanWatchCurrentReplay() const
    {
        return !_launching && _recorder && _recorder->HasRecordedData();
    }

    void PauseMenuReplayController::HandleDidPause()
    {
        if (_competeGameplayState && _competeGameplayState->IsLiveGameplayActive())
        {
            return;
        }

        _launching = false;
        _pausedSongTime = _audioTimeSyncController ? _audioTimeSyncController->songTime : 0.0f;
        HideConfirmation(false);
        SyncWatchButtonLayout();
        UpdateWatchButtonVisuals();
    }

    void PauseMenuReplayController::HandleDidResume()
    {
        HideConfirmation(false);
    }

    void PauseMenuReplayController::HandlePauseAction()
    {
        HideConfirmation(false);
    }

    void PauseMenuReplayController::BuildWatchButton()
    {
        UnityEngine::UI::Button* templateButton = _pauseMenuManager->_backButton.ptr();
        if (!templateButton) templateButton = _pauseMenuManager->_restartButton.ptr();
        if (!templateButton) templateButton = _pauseMenuManager->_continueButton.ptr();
        if (!templateButton)
        {
            return;
        }

        auto buttonParent = templateButton->get_transform()->get_parent();
        auto* buttonsRow = buttonParent ? il2cpp_utils::try_cast<UnityEngine::RectTransform>(buttonParent.ptr()).value_or(nullptr) : nullptr;
        auto menuParent = buttonsRow ? buttonsRow->get_parent() : UnityW<UnityEngine::Transform>(nullptr);
        auto* menuRoot = menuParent ? il2cpp_utils::try_cast<UnityEngine::RectTransform>(menuParent.ptr()).value_or(nullptr) : nullptr;
        if (!buttonsRow || !menuRoot)
        {
            return;
        }

        _menuRoot = menuRoot;
        if (_pauseMenuManager && _pauseMenuManager->_levelBar)
        {
            auto levelBarTransform = _pauseMenuManager->_levelBar->get_transform();
            _levelBarRect = levelBarTransform ? il2cpp_utils::try_cast<UnityEngine::RectTransform>(levelBarTransform.ptr()).value_or(nullptr) : nullptr;
        }
        _buttonsRow = buttonsRow;
        auto templateTransform = templateButton->get_transform();
        _templateButtonRect = templateTransform ? il2cpp_utils::try_cast<UnityEngine::RectTransform>(templateTransform.ptr()).value_or(nullptr) : nullptr;

        auto* rowObject = UnityEngine::GameObject::New_ctor(StringW("ScoreSaberWatchReplayRow"));
        rowObject->set_layer(5);
        auto* rowRect = rowObject->AddComponent<UnityEngine::RectTransform*>();
        rowRect->SetParent(menuRoot, false);

        auto* rowLayoutElement = rowObject->AddComponent<UnityEngine::UI::LayoutElement*>();
        rowLayoutElement->set_ignoreLayout(true);

        auto* rowLayout = rowObject->AddComponent<UnityEngine::UI::HorizontalLayoutGroup*>();
        rowLayout->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
        rowLayout->set_childControlWidth(false);
        rowLayout->set_childControlHeight(false);
        rowLayout->set_childForceExpandWidth(false);
        rowLayout->set_childForceExpandHeight(false);

        auto* watchButton = UnityEngine::Object::Instantiate(templateButton, rowRect, false);
        watchButton->set_name(StringW("ScoreSaberWatchReplayButton"));
        watchButton->get_gameObject()->SetActive(true);

        StripLocalizationComponents(watchButton->get_gameObject());
        if (auto* fitter = watchButton->GetComponent<UnityEngine::UI::ContentSizeFitter*>())
        {
            UnityEngine::Object::DestroyImmediate(fitter);
        }

        watchButton->set_onClick(UnityEngine::UI::Button::ButtonClickedEvent::New_ctor());
        SafePtr<PauseMenuReplayController> self(this);
        watchButton->get_onClick()->AddListener(
            custom_types::MakeDelegate<UnityEngine::Events::UnityAction*>(
                std::function<void()>([self]() {
                    if (self) self->OnWatchButtonClicked();
                })));
        _watchButtonHasNativeClickSound = watchButton->GetComponent<GlobalNamespace::SignalOnUIButtonClick*>() != nullptr;

        ConfigureButtonLabel(watchButton);

        _watchRowObject = rowObject;
        _watchRowRect = rowRect;
        _watchButton = watchButton;
        auto watchTransform = watchButton->get_transform();
        _watchButtonRect = watchTransform ? il2cpp_utils::try_cast<UnityEngine::RectTransform>(watchTransform.ptr()).value_or(nullptr) : nullptr;

        auto* hook = rowObject->AddComponent<PauseMenuLayoutSyncHook*>();
        hook->OnSynced = [self]() {
            if (self) self->SyncWatchButtonLayout();
        };

        SyncWatchButtonLayout();
        UpdateWatchButtonVisuals();
    }

    void PauseMenuReplayController::SyncWatchButtonLayout()
    {
        if (!_watchButtonRect || !_watchRowRect || !_templateButtonRect || !_buttonsRow || !_menuRoot)
        {
            return;
        }

        UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(_menuRoot.ptr());
        UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(_buttonsRow.ptr());
        if (_levelBarRect && _levelBarRect->get_gameObject()->get_activeSelf())
        {
            UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(_levelBarRect.ptr());
        }

        UnityEngine::Vector2 buttonSize = _templateButtonRect->get_rect().get_size();
        if (buttonSize.x <= 0.1f || buttonSize.y <= 0.1f)
        {
            buttonSize = _templateButtonRect->get_sizeDelta();
        }
        if (buttonSize.x <= 0.1f || buttonSize.y <= 0.1f)
        {
            buttonSize = {DefaultButtonWidth, DefaultButtonHeight};
        }

        _watchRowRect->set_localScale(_buttonsRow->get_localScale());
        _watchRowRect->set_anchorMin({0.5f, 0.5f});
        _watchRowRect->set_anchorMax({0.5f, 0.5f});
        _watchRowRect->set_pivot({0.5f, 0.5f});
        _watchRowRect->set_sizeDelta(buttonSize);

        _watchButtonRect->set_localScale(_templateButtonRect->get_localScale());
        _watchButtonRect->set_anchorMin({0.5f, 0.5f});
        _watchButtonRect->set_anchorMax({0.5f, 0.5f});
        _watchButtonRect->set_pivot({0.5f, 0.5f});
        _watchButtonRect->set_sizeDelta(buttonSize);
        _watchButtonRect->set_anchoredPosition({0.0f, 0.0f});

        float scaleX = std::abs(_watchRowRect->get_localScale().x * _watchButtonRect->get_localScale().x);
        float scaleY = std::abs(_watchRowRect->get_localScale().y * _watchButtonRect->get_localScale().y);
        if (scaleX <= 0.0001f) scaleX = 1.0f;
        if (scaleY <= 0.0001f) scaleY = 1.0f;

        UnityEngine::RectTransform* anchorRect = (_levelBarRect && _levelBarRect->get_gameObject()->get_activeSelf())
            ? _levelBarRect.ptr()
            : _buttonsRow.ptr();
        UnityEngine::Vector3 topLeftLocal;
        if (!TryGetTopLeftInRootSpace(anchorRect, _menuRoot.ptr(), topLeftLocal))
        {
            UnityEngine::Vector3 rowLocalPos = _buttonsRow->get_localPosition();
            float halfRowW = std::max(buttonSize.x * 1.5f, _buttonsRow->get_sizeDelta().x * 0.5f) * scaleX;
            float halfRowH = buttonSize.y * 0.5f * scaleY;
            topLeftLocal = {rowLocalPos.x - halfRowW, rowLocalPos.y + halfRowH, rowLocalPos.z};
        }

        float halfButtonW = buttonSize.x * 0.5f * scaleX;
        float halfButtonH = buttonSize.y * 0.5f * scaleY;
        float gap = ButtonGapAboveLevelBar * scaleY;
        float leftOffset = ButtonLeftOffset * scaleX;
        _watchRowRect->set_localPosition({topLeftLocal.x + halfButtonW - leftOffset, topLeftLocal.y + halfButtonH + gap, _buttonsRow->get_localPosition().z});
    }

    void PauseMenuReplayController::EnsureConfirmModalCreated()
    {
        if (_modalScreen)
        {
            return;
        }

        _modalScreen = BSML::FloatingScreen::CreateFloatingScreen(
            {ModalWidth, ModalHeight},
            false,
            UnityEngine::Vector3::get_zero(),
            UnityEngine::Quaternion::get_identity());
        _modalScreen->set_name(StringW("ScoreSaberPauseReplayConfirmScreen"));
        if (auto* mask = _modalScreen->GetComponent<UnityEngine::UI::RectMask2D*>())
        {
            UnityEngine::Object::Destroy(mask);
        }

        if (auto* screenCanvas = _modalScreen->GetComponent<UnityEngine::Canvas*>())
        {
            screenCanvas->set_sortingOrder(ModalSortingOrder);
        }

        _parser = BSML::parse_and_construct(IncludedAssets::PauseReplayConfirmModal_bsml, _modalScreen->get_transform(), this);
        if (_confirmModal)
        {
            _blockerClickedDelegate = {&PauseMenuReplayController::CancelClicked, this};
            _confirmModal->add_blockerClickedEvent(_blockerClickedDelegate->ptr());
        }

        _modalScreen->get_gameObject()->SetActive(false);
    }

    void PauseMenuReplayController::OnWatchButtonClicked()
    {
        if (!CanWatchCurrentReplay())
        {
            return;
        }

        if (!_watchButtonHasNativeClickSound)
        {
            Features::Leaderboards::UI::UIElements::PlayClickSound();
        }

        ShowConfirmation();
    }

    void PauseMenuReplayController::ShowConfirmation()
    {
        if (!_watchButtonRect || !CanWatchCurrentReplay())
        {
            return;
        }

        EnsureConfirmModalCreated();
        if (!_modalScreen || !_confirmModal)
        {
            return;
        }

        _confirmVisible = true;
        if (_confirmBodyText)
        {
            _confirmBodyText->set_text(StringW(fmt::format(
                "This ends your current run and watches the replay up to {}.",
                Features::Leaderboards::UI::LeaderboardFormatting::Duration(_pausedSongTime))));
        }

        PositionModalScreen();
        _modalScreen->get_gameObject()->SetActive(true);
        Features::Leaderboards::UI::UIElements::ShowModal(_confirmModal.ptr(), false, true, ModalSortingOrder);
        _pauseMenuManager->set_enabled(false);
    }

    void PauseMenuReplayController::PositionModalScreen()
    {
        UnityEngine::RectTransform* centerAnchor = _buttonsRow ? _buttonsRow.ptr() : _watchButtonRect.ptr();
        if (!centerAnchor) return;

        auto corners = ArrayW<UnityEngine::Vector3>(4);
        centerAnchor->GetWorldCorners(corners);
        UnityEngine::Vector3 center{
            (corners[0].x + corners[1].x + corners[2].x + corners[3].x) * 0.25f,
            (corners[0].y + corners[1].y + corners[2].y + corners[3].y) * 0.25f,
            (corners[0].z + corners[1].z + corners[2].z + corners[3].z) * 0.25f};
        UnityEngine::Vector3 forwardDirection = centerAnchor->get_forward();
        UnityEngine::Vector3 targetPos{
            center.x - forwardDirection.x * ModalForwardOffset,
            center.y - forwardDirection.y * ModalForwardOffset,
            center.z - forwardDirection.z * ModalForwardOffset};

        _modalScreen->get_transform()->SetPositionAndRotation(targetPos, centerAnchor->get_rotation());
    }

    void PauseMenuReplayController::CancelClicked()
    {
        HideConfirmation(true);
    }

    void PauseMenuReplayController::ConfirmClicked()
    {
        ConfirmWatchReplay();
    }

    void PauseMenuReplayController::HideConfirmation(bool restorePauseMenu)
    {
        if (!_confirmVisible)
        {
            return;
        }

        _confirmVisible = false;
        if (_confirmModal)
        {
            Features::Leaderboards::UI::UIElements::HideModalImmediate(_confirmModal.ptr());
        }

        if (_modalScreen)
        {
            _modalScreen->get_gameObject()->SetActive(false);
        }

        if (restorePauseMenu && _pauseMenuManager && !_launching)
        {
            _pauseMenuManager->set_enabled(true);
        }
    }

    void PauseMenuReplayController::ConfirmWatchReplay()
    {
        if (!CanWatchCurrentReplay())
        {
            HideConfirmation(true);
            return;
        }

        _launching = true;
        auto replayFile = _recorder->Snapshot();
        HideConfirmation(false);

        if (_pendingReplayLaunchService && _gameplayCoreSceneSetupData)
        {
            std::string modifiers;
            if (_gameplayCoreSceneSetupData->gameplayModifiers)
            {
                modifiers = JoinModifiers(Core::Gameplay::ScoreSaberGameplayModifiers::ToCodeList(
                    _gameplayCoreSceneSetupData->gameplayModifiers,
                    1.0f));
            }
            _pendingReplayLaunchService->Queue(
                std::move(replayFile),
                _gameplayCoreSceneSetupData->beatmapLevel,
                _gameplayCoreSceneSetupData->beatmapKey,
                std::move(modifiers));
        }

        if (_returnToMenuController)
        {
            _returnToMenuController->ReturnToMenu();
        }
    }

    void PauseMenuReplayController::UpdateWatchButtonVisuals()
    {
        if (_watchButton)
        {
            _watchButton->set_interactable(CanWatchCurrentReplay());
        }
    }
}
