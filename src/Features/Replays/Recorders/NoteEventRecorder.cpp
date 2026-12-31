#include "Features/Replays/Recorders/NoteEventRecorder.hpp"
#include "Features/Replays/Format/ReplayFile.hpp"
#include <GlobalNamespace/AudioTimeSyncController.hpp>
#include <GlobalNamespace/CutScoreBuffer.hpp>
#include <GlobalNamespace/ISaberSwingRatingCounter.hpp>
#include <GlobalNamespace/NoteController.hpp>
#include <GlobalNamespace/NoteCutInfo.hpp>
#include <GlobalNamespace/NoteData.hpp>
#include <GlobalNamespace/GoodCutScoringElement.hpp>
#include <GlobalNamespace/IReadonlyCutScoreBuffer.hpp>
#include <GlobalNamespace/ScoreController.hpp>
#include <GlobalNamespace/ScoringElement.hpp>
#include <System/Action_1.hpp>
#include <UnityEngine/Quaternion.hpp>
#include <UnityEngine/Resources.hpp>
#include <UnityEngine/Time.hpp>
#include <UnityEngine/Vector3.hpp>
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include <custom-types/shared/delegate.hpp>
#include <functional>

using namespace UnityEngine;
using namespace GlobalNamespace;
using namespace ScoreSaber::Data::Private;
using namespace System::Collections::Generic;

DEFINE_TYPE(ScoreSaber::ReplaySystem::Recorders, NoteEventRecorder);

namespace ScoreSaber::ReplaySystem::Recorders
{
    void NoteEventRecorder::ctor(AudioTimeSyncController* audioTimeSyncController, ScoreController* scoreController, BeatmapObjectManager* beatmapObjectManager, ScoreSaber::Features::Live::Replay::LiveReplayStreamingService* liveReplayStreamingService)
    {
        INVOKE_CTOR();
        _audioTimeSyncController = audioTimeSyncController;
        _scoreController = scoreController;
        _beatmapObjectManager = beatmapObjectManager;
        _liveReplayStreamingService = liveReplayStreamingService;
    }

    void NoteEventRecorder::Initialize()
    {
        scoringForNoteStartedDelegate = { &NoteEventRecorder::ScoreController_scoringForNoteStartedEvent, this }; 
        scoringForNoteFinishedDelegate = { &NoteEventRecorder::ScoreController_scoringForNoteFinishedEvent, this };
        handleNoteWasCutDelegate = { &NoteEventRecorder::BadCutInfoCollector, this };
        
        _scoreController->___scoringForNoteStartedEvent += scoringForNoteStartedDelegate;
        _scoreController->___scoringForNoteFinishedEvent += scoringForNoteFinishedDelegate;
        _beatmapObjectManager->___noteWasCutEvent += handleNoteWasCutDelegate;
    }

    void NoteEventRecorder::Dispose()
    {
        if(_scoreController) {
            _scoreController->___scoringForNoteStartedEvent -= scoringForNoteStartedDelegate;
            _scoreController->___scoringForNoteFinishedEvent -= scoringForNoteFinishedDelegate;
        }
        if(_beatmapObjectManager)
            _beatmapObjectManager->___noteWasCutEvent -= handleNoteWasCutDelegate;

        scoringForNoteStartedDelegate->clear();
        scoringForNoteFinishedDelegate->clear();
        handleNoteWasCutDelegate->clear();
    }

    void NoteEventRecorder::ScoreController_scoringForNoteStartedEvent(ScoringElement* element)
    {
        if (auto goodCut = i2c::try_cast<GoodCutScoringElement*>(element))
        {
            _scoringStartInfo.emplace(goodCut, _audioTimeSyncController->songTime);
        }
    }

    void NoteEventRecorder::ScoreController_scoringForNoteFinishedEvent(ScoringElement* element)
    {
        auto noteData = element->noteData;
        NoteID noteID = NoteID(noteData->time, (int)noteData->noteLineLayer, noteData->lineIndex, (int)noteData->colorType, (int)noteData->cutDirection,
                               (int)noteData->gameplayType, (int)noteData->scoringType, noteData->cutDirectionAngleOffset);

        if (auto goodCut = i2c::try_cast<GoodCutScoringElement*>(element))
        {
            auto cutTime = _scoringStartInfo[goodCut];
            auto noteCutInfo = goodCut->cutScoreBuffer->noteCutInfo;
            _scoringStartInfo.erase(goodCut);
            _noteKeyframes.push_back(NoteEvent(noteID, NoteEventType::GoodCut, VRPosition(noteCutInfo.cutPoint),
                                               VRPosition(noteCutInfo.cutNormal), VRPosition(noteCutInfo.saberDir),
                                               (int)noteCutInfo.saberType, noteCutInfo.directionOK,
                                               noteCutInfo.saberSpeed, noteCutInfo.cutAngle,
                                               noteCutInfo.cutDistanceToCenter, noteCutInfo.cutDirDeviation,
                                               goodCut->cutScoreBuffer->beforeCutSwingRating, goodCut->cutScoreBuffer->afterCutSwingRating,
                                               cutTime, Time::get_timeScale(), _audioTimeSyncController->timeScale,
                                               
                                               noteCutInfo.timeDeviation, VRRotation(noteCutInfo.worldRotation), VRRotation(noteCutInfo.inverseWorldRotation),
                                               VRRotation(noteCutInfo.noteRotation), VRPosition(noteCutInfo.notePosition)));
            _liveReplayStreamingService->RecordNote(_noteKeyframes.back());
        }
        else if (auto badCut = i2c::try_cast<BadCutScoringElement*>(element))
        {
            auto badCutEventType = noteData->colorType == ColorType::None ? NoteEventType::Bomb : NoteEventType::BadCut;
            auto noteCutInfo = _collectedBadCutInfos[badCut->noteData];
            _collectedBadCutInfos.erase(badCut->noteData);
            _noteKeyframes.push_back(NoteEvent(noteID, badCutEventType, VRPosition(noteCutInfo.cutPoint),
                                               VRPosition(noteCutInfo.cutNormal), VRPosition(noteCutInfo.saberDir),
                                               (int)noteCutInfo.saberType, noteCutInfo.directionOK,
                                               noteCutInfo.saberSpeed, noteCutInfo.cutAngle,
                                               noteCutInfo.cutDistanceToCenter, noteCutInfo.cutDirDeviation,
                                               0, 0, _audioTimeSyncController->songTime, Time::get_timeScale(), _audioTimeSyncController->timeScale,
                                               
                                               noteCutInfo.timeDeviation, VRRotation(noteCutInfo.worldRotation), VRRotation(noteCutInfo.inverseWorldRotation),
                                               VRRotation(noteCutInfo.noteRotation), VRPosition(noteCutInfo.notePosition)));
            _liveReplayStreamingService->RecordNote(_noteKeyframes.back());
        }
        else if (noteData->colorType != ColorType::None && i2c::try_cast<MissScoringElement*>(element))
        {
            _noteKeyframes.push_back(NoteEvent(noteID, NoteEventType::Miss, VRPosition(), VRPosition(), VRPosition(), (int)noteData->colorType,
                                               false, 0,
                                               0, 0, 0, 0, 0, _audioTimeSyncController->songTime, Time::get_timeScale(), _audioTimeSyncController->timeScale,
                                               
                                               // I couldn't find where to grab these for misses
                                               0, VRRotation(), VRRotation(),
                                               VRRotation(), VRPosition()));
            _liveReplayStreamingService->RecordNote(_noteKeyframes.back());
        }
    }

    void NoteEventRecorder::BadCutInfoCollector(NoteController* noteController, by_ref<NoteCutInfo const> noteCutInfo)
    {
        _collectedBadCutInfos.emplace(noteController->noteData, *noteCutInfo);
    }

    vector<NoteEvent> NoteEventRecorder::Export()
    {
        return _noteKeyframes;
    }
} // namespace ScoreSaber::ReplaySystem::Recorders