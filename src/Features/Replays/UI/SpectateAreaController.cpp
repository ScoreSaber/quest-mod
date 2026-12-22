#include "Utils/SafePtr.hpp"
#include "Features/Replays/UI/SpectateAreaController.hpp"

#include "Data/Private/Settings.hpp"

#include <GlobalNamespace/ColorExtensions.hpp>
#include <GlobalNamespace/ColorNoteVisuals.hpp>
#include <GlobalNamespace/MaterialPropertyBlockController.hpp>
#include <GlobalNamespace/Saber.hpp>
#include <GlobalNamespace/SaberMovementData.hpp>
#include <System/Action.hpp>
#include <System/Action_1.hpp>
#include "Tweening/Vector3Tween.hpp"
#include <UnityEngine/MaterialPropertyBlock.hpp>
#include <UnityEngine/Mathf.hpp>
#include <UnityEngine/RectTransformUtility.hpp>
#include <UnityEngine/Vector2.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Transform.hpp>
#include "logging.hpp"
#include <custom-types/shared/delegate.hpp>
#include "Utils/OperatorOverloads.hpp"

#include <functional>

using namespace UnityEngine;
using namespace GlobalNamespace;
using namespace ScoreSaber::Data::Private;

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, SpectateAreaController);

namespace ScoreSaber::ReplaySystem::UI
{
    void SpectateAreaController::ctor(Zenject::DiContainer* diContainer, Tweening::TimeTweeningManager* timeTweeningManager)
    {
        INVOKE_CTOR();
        NoteData::GameplayType normal = NoteData::GameplayType::Normal;
        _gameNoteControllerPool = diContainer->ResolveId<GameNoteController::Pool*>(static_cast<System::Object*>(i2c::functions::value_box(i2c::class_of<NoteData::GameplayType>(), &normal)));
        _timeTweeningManager = timeTweeningManager;
    }

    void SpectateAreaController::AnimateTo(StringW poseID)
    {
        auto pose = TryGetPose(poseID);
        if (!pose) {
            return;
        }

        if (_statusTween) {
            _statusTween->Kill();
            _statusTween = nullptr;
        }

        if (!_activeNote) {
            _activeNote = _gameNoteControllerPool->Spawn();
            _activeNote->enabled = false;
            _activeNote->transform->localScale = Vector3::get_zero();
            _initialQuaternion = _activeNote->noteTransform->localRotation;
            _activeNote->transform->localPosition = *pose;
            _activeNote->transform->localRotation = Quaternion::get_identity();
            _activeNote->noteTransform->localPosition = Vector3::get_zero();
            _activeNote->noteTransform->localRotation = Quaternion::Euler(45, 45, 45);

            auto visuals = _activeNote->GetComponent<ColorNoteVisuals*>();
            visuals->showCircle = false;
            visuals->showArrow = false;
            auto color = ColorExtensions::ColorWithAlpha(Color::get_cyan(), 3.0f);
            visuals->_noteColor = color;

            // iteral visuals materialPropertyBlockControllers

            auto blocks = visuals->_materialPropertyBlockControllers;
            for (int i = 0; i < blocks->max_length; i++)
            {
                auto block = blocks->_values[i];
                block->materialPropertyBlock->SetColor(_colorID, color);
                block->ApplyChanges();
            }
            _despawned = true;
        }

        if (_despawned) {
            _activeNote->gameObject->SetActive(true);
            SafePtr<SpectateAreaController> self(this);
            auto updateNoteScaleDelegate = custom_types::MakeDelegate<System::Action_1<Vector3>*>(i2c::class_of<System::Action_1<Vector3>*>(), std::function<void(Vector3)>([self](Vector3 scale) {
                if (self) self->UpdateNoteScale(scale);
            }));
            _statusTween = Tweening::Vector3Tween::New_ctor(Vector3::get_zero(), Vector3::get_one(), updateNoteScaleDelegate, 0.5f, EaseType::OutElastic, 0);
            _timeTweeningManager->AddTween(_statusTween, _activeNote);
            _despawned = false;
        }

        if (_movementTween) {
            _movementTween->Kill();
            _movementTween = nullptr;
        }
        _activeNote->gameObject->SetActive(true);
        SafePtr<SpectateAreaController> selfMove(this);
        auto movementTweenDelegate = custom_types::MakeDelegate<System::Action_1<Vector3>*>(i2c::class_of<System::Action_1<Vector3>*>(), std::function<void(Vector3)>([selfMove](Vector3 val) {
            if (selfMove && selfMove->_activeNote) selfMove->_activeNote->transform->localPosition = val;
        }));
        _movementTween = Tweening::Vector3Tween::New_ctor(_activeNote->transform->localPosition, *pose, movementTweenDelegate, 0.75f, EaseType::OutQuart, 0);
        _timeTweeningManager->AddTween(_movementTween, _activeNote);
    }

    void SpectateAreaController::JumpToCallback(StringW poseID)
    {
        auto pose = TryGetPose(poseID);
        if (!pose) {
            return;
        }

        if (DidUpdatePlayerSpectatorPose) {
            DidUpdatePlayerSpectatorPose(*pose, Quaternion::get_identity());
        }
    }

    void SpectateAreaController::Dismiss()
    {
        if (!_activeNote) {
            return;
        }

        _despawned = true;
        if (_statusTween) {
            _statusTween->Kill();
            _statusTween = nullptr;
        }
        if (_movementTween) {
            _movementTween->Kill();
            _movementTween = nullptr;
        }
        SafePtr<SpectateAreaController> self(this);
        auto updateNoteScaleDelegate = custom_types::MakeDelegate<System::Action_1<Vector3>*>(i2c::class_of<System::Action_1<Vector3>*>(), std::function<void(Vector3)>([self](Vector3 scale) {
            if (self) self->UpdateNoteScale(scale);
        }));
        _statusTween = Tweening::Vector3Tween::New_ctor(Vector3::get_one(), Vector3::get_zero(), updateNoteScaleDelegate, 0.5f, EaseType::OutQuart, 0);
        _statusTween->onCompleted = custom_types::MakeDelegate<System::Action*>(i2c::class_of<System::Action*>(), std::function<void()>([self]() {
            if (self) self->DespawnActiveNote();
        }));
        _timeTweeningManager->AddTween(_statusTween, _activeNote);
    }

    void SpectateAreaController::Tick()
    {
        if (_activeNote) {
            _activeNote->transform->Rotate(Vector3::get_up() * 0.5);
        }
    }

    void SpectateAreaController::UpdateNoteScale(Vector3 scale)
    {
        if (_activeNote) {
            _activeNote->transform->localScale = scale;
        }
    }
    void SpectateAreaController::DespawnActiveNote()
    {
        _despawned = true;
        if (_statusTween) {
            _statusTween->Kill();
            _statusTween = nullptr;
        }
        if (_movementTween) {
            _movementTween->Kill();
            _movementTween = nullptr;
        }
        _activeNote->gameObject->SetActive(false);
    }
    std::optional<Vector3> SpectateAreaController::TryGetPose(StringW poseID)
    {
        for (auto &sp : Settings::spectatorPositions) {
            if (sp.name == poseID) {
                return Vector3(sp.spectatorPose.x, sp.spectatorPose.y, sp.spectatorPose.z);
            }
        }
        return std::nullopt;
    }

    void SpectateAreaController::Dispose()
    {
        if (_timeTweeningManager && _activeNote) {
            _timeTweeningManager->KillAllTweens(_activeNote);
        }
    }

} // namespace ScoreSaber::ReplaySystem::UI