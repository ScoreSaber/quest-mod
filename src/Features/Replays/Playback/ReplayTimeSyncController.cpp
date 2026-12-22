#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"

#include "Features/Replays/Playback/CutSoundEffectBuffer.hpp"
#include "logging.hpp"

#include <GlobalNamespace/BombNoteController.hpp>
#include <GlobalNamespace/BurstSliderGameNoteController.hpp>
#include <GlobalNamespace/CallbacksInTime.hpp>
#include <GlobalNamespace/GameNoteController.hpp>
#include <GlobalNamespace/NoteCutSoundEffect.hpp>
#include <GlobalNamespace/NoteCutSoundEffectManager.hpp>
#include <GlobalNamespace/ObstacleController.hpp>
#include <System/Collections/Generic/Dictionary_2.hpp>
#include <System/Collections/Generic/LinkedListNode_1.hpp>
#include <System/Collections/Generic/List_1.hpp>
#include <UnityEngine/AudioSource.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Time.hpp>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::ReplaySystem::Playback, ReplayTimeSyncController);

namespace ScoreSaber::ReplaySystem::Playback
{
    namespace
    {
        constexpr float MinSpeed = 0.1f;
        constexpr float MaxSpeed = 2.0f;

        template <typename TController>
        void ResetBeatmapObject(TController controller)
        {
            if (!controller) return;
            controller->Hide(false);
            controller->Pause(false);
            controller->set_enabled(true);
            controller->get_gameObject()->SetActive(true);
            controller->Dissolve(0.0f);
        }

        template <typename TControllers>
        void ResetBeatmapObjects(TControllers controllers)
        {
            if (!controllers) return;
            for (int i = 0; i < controllers->Count; ++i)
            {
                ResetBeatmapObject(controllers->get_Item(i));
            }
        }
    }

    void ReplayTimeSyncController::ctor(
        GlobalNamespace::AudioTimeSyncController* audioTimeSyncController,
        GlobalNamespace::AudioTimeSyncController::InitData* audioInitData,
        GlobalNamespace::BasicBeatmapObjectManager* basicBeatmapObjectManager,
        GlobalNamespace::NoteCutSoundEffectManager* noteCutSoundEffectManager,
        GlobalNamespace::BeatmapCallbacksController::InitData* callbackInitData,
        GlobalNamespace::BeatmapCallbacksController* beatmapObjectCallbackController,
        ReplayPlaybackContext* replayContext,
        Zenject::DiContainer* container)
    {
        INVOKE_CTOR();
        _audioTimeSyncController = audioTimeSyncController;
        _audioInitData = audioInitData;
        _basicBeatmapObjectManager = basicBeatmapObjectManager;
        _noteCutSoundEffectManager = noteCutSoundEffectManager;
        _callbackInitData = callbackInitData;
        _beatmapObjectCallbackController = beatmapObjectCallbackController;
        _audioManagerSO = _noteCutSoundEffectManager ? _noteCutSoundEffectManager->_audioManager : nullptr;

        _comboPlayer = container->Resolve<ComboPlayer*>();
        _energyPlayer = container->Resolve<EnergyPlayer*>();
        _heightPlayer = container->TryResolve<HeightPlayer*>();
        _multiplierPlayer = container->Resolve<MultiplierPlayer*>();
        _notePlayer = container->Resolve<NotePlayer*>();
        _posePlayer = container->Resolve<PosePlayer*>();
        _scorePlayer = container->Resolve<ScorePlayer*>();

        _failLimit = 0.0f;
        _recordedEndTime = 0.0f;
        if (replayContext)
        {
            auto file = replayContext->GetReplayFile();
            if (file)
            {
                if (!replayContext->HasModifier("NF") && file->metadata && file->metadata->FailTime > 0.0f)
                {
                    _failLimit = file->metadata->FailTime;
                }
                if (!file->poseKeyframes.empty())
                {
                    _recordedEndTime = file->poseKeyframes.back().Time;
                }
            }
        }
    }

    void ReplayTimeSyncController::Tick()
    {
    }

    bool ReplayTimeSyncController::IsPlaying()
    {
        return _audioTimeSyncController && _audioTimeSyncController->state == GlobalNamespace::IAudioTimeSource::State::Playing;
    }

    float ReplayTimeSyncController::SongTime()
    {
        return _audioTimeSyncController ? _audioTimeSyncController->songTime : 0.0f;
    }

    float ReplayTimeSyncController::SongLength()
    {
        return _audioTimeSyncController ? _audioTimeSyncController->songLength : 0.0f;
    }

    float ReplayTimeSyncController::SpeedRatio()
    {
        if (!_audioTimeSyncController || !_audioInitData || _audioInitData->timeScale <= 0.0f)
        {
            return 1.0f;
        }
        return _audioTimeSyncController->timeScale / _audioInitData->timeScale;
    }

    float ReplayTimeSyncController::SeekLimit()
    {
        float limit = SongLength();
        if (_failLimit > 0.0f)
        {
            limit = std::min(_failLimit, limit);
        }
        else if (_recordedEndTime > 0.0f && _recordedEndTime < limit - 0.5f)
        {
            limit = _recordedEndTime;
        }
        return limit;
    }

    void ReplayTimeSyncController::TogglePause()
    {
        if (!_audioTimeSyncController) return;
        if (IsPlaying())
        {
            CancelAllHitSounds();
            _audioTimeSyncController->Pause();
        }
        else if (_audioTimeSyncController->state == GlobalNamespace::IAudioTimeSource::State::Paused)
        {
            _audioTimeSyncController->Resume();
        }
    }

    void ReplayTimeSyncController::StepSpeed(float delta)
    {
        if (!_audioInitData) return;
        float ratio = std::round(SpeedRatio() / SpeedStep) * SpeedStep + delta;
        OverrideTimeScale(std::clamp(ratio, MinSpeed, MaxSpeed) * _audioInitData->timeScale);
    }

    void ReplayTimeSyncController::SetSpeed(float ratio)
    {
        if (_audioInitData)
        {
            OverrideTimeScale(std::clamp(ratio, MinSpeed, MaxSpeed) * _audioInitData->timeScale);
        }
    }

    void ReplayTimeSyncController::ResetSpeed()
    {
        if (_audioInitData)
        {
            OverrideTimeScale(_audioInitData->timeScale);
        }
    }

    void ReplayTimeSyncController::SeekBy(float seconds)
    {
        OverrideTime(std::clamp(SongTime() + seconds, 0.0f, SeekLimit()));
    }

    void ReplayTimeSyncController::UpdateTimes()
    {
        if (!_audioTimeSyncController) return;
        float t = _audioTimeSyncController->songTime;
        if (_heightPlayer) _heightPlayer->TimeUpdate(t);
        if (_energyPlayer) _energyPlayer->TimeUpdate(t);
        if (_comboPlayer) _comboPlayer->TimeUpdate(t);
        if (_multiplierPlayer) _multiplierPlayer->TimeUpdate(t);
        if (_scorePlayer) _scorePlayer->TimeUpdate(t);
        if (_posePlayer) _posePlayer->TimeUpdate(t);
        if (_notePlayer) _notePlayer->TimeUpdate(t);
    }

    void ReplayTimeSyncController::OverrideTime(float time)
    {
        if (!_audioTimeSyncController) return;
        if (std::abs(time - _audioTimeSyncController->songTime) <= 0.25f) return;

        CutSoundEffectBuffer::SetBuffering(true);
        CancelAllHitSounds();

        if (_basicBeatmapObjectManager)
        {
            if (_basicBeatmapObjectManager->_basicGameNotePoolContainer)
                ResetBeatmapObjects(_basicBeatmapObjectManager->_basicGameNotePoolContainer->activeItems);
            if (_basicBeatmapObjectManager->_burstSliderHeadGameNotePoolContainer)
                ResetBeatmapObjects(_basicBeatmapObjectManager->_burstSliderHeadGameNotePoolContainer->activeItems);
            if (_basicBeatmapObjectManager->_burstSliderGameNotePoolContainer)
                ResetBeatmapObjects(_basicBeatmapObjectManager->_burstSliderGameNotePoolContainer->activeItems);
            if (_basicBeatmapObjectManager->_bombNotePoolContainer)
                ResetBeatmapObjects(_basicBeatmapObjectManager->_bombNotePoolContainer->activeItems);
            ResetBeatmapObjects(_basicBeatmapObjectManager->activeObstacleControllers);
        }

        bool wasPlaying = _audioTimeSyncController->state == GlobalNamespace::IAudioTimeSource::State::Playing;
        _audioTimeSyncController->Pause();
        _audioTimeSyncController->SeekTo(time / _audioTimeSyncController->timeScale);
        if (wasPlaying)
        {
            _audioTimeSyncController->Resume();
        }

        if (_callbackInitData)
        {
            _callbackInitData->startFilterTime = time;
        }
        if (_beatmapObjectCallbackController)
        {
            _beatmapObjectCallbackController->_startFilterTime = time;
            auto callbacks = _beatmapObjectCallbackController->_callbacksInTimes;
            if (callbacks)
            {
                auto itr = callbacks->GetEnumerator();
                while (itr.MoveNext())
                {
                    auto callback = itr._current.value;
                    if (callback && callback->lastProcessedNode &&
                        callback->lastProcessedNode->item && callback->lastProcessedNode->item->time > time)
                    {
                        callback->lastProcessedNode = nullptr;
                    }
                }
            }
            _beatmapObjectCallbackController->_prevSongTime = time - 0.01f;
            _beatmapObjectCallbackController->_songTime = time;
        }

        _audioTimeSyncController->_songTime = time;
        _audioTimeSyncController->Update();
        UpdateTimes();
    }

    void ReplayTimeSyncController::OverrideTimeScale(float newScale)
    {
        if (!_audioTimeSyncController || !_audioTimeSyncController->_audioSource || !_audioInitData) return;

        CancelAllHitSounds();
        _audioTimeSyncController->_audioSource->set_pitch(newScale);
        _audioTimeSyncController->_timeScale = newScale;
        _audioTimeSyncController->_audioStartTimeOffsetSinceStart =
            (UnityEngine::Time::get_timeSinceLevelLoad() * _audioTimeSyncController->timeScale)
            - (_audioTimeSyncController->songTime + _audioInitData->songTimeOffset);

        if (_audioManagerSO)
        {
            _audioManagerSO->musicPitch = 1.0f / newScale;
        }
        _audioTimeSyncController->Update();
    }

    void ReplayTimeSyncController::CancelAllHitSounds()
    {
        if (!_noteCutSoundEffectManager) return;

        auto noteCutPool = _noteCutSoundEffectManager->_noteCutSoundEffectPoolContainer;
        if (noteCutPool && noteCutPool->activeItems)
        {
            auto items = noteCutPool->activeItems;
            for (int i = 0; i < items->Count; ++i)
            {
                auto effect = items->get_Item(i);
                if (effect && effect->get_isActiveAndEnabled())
                {
                    effect->StopPlayingAndFinish();
                }
            }
        }
        _noteCutSoundEffectManager->_prevNoteATime = -1.0f;
        _noteCutSoundEffectManager->_prevNoteBTime = -1.0f;
    }
}
