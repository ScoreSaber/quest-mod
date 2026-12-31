
#include "Features/Replays/Recorders/MainRecorder.hpp"
#include "Features/Replays/Format/ReplayFile.hpp"
#include "Features/Replays/Format/ReplayWriter.hpp"
#include "Features/Replays/Recorders/EnergyEventRecorder.hpp"
#include "Features/Replays/Recorders/HeightEventRecorder.hpp"
#include "Features/Replays/Recorders/MetadataRecorder.hpp"
#include "Features/Replays/Recorders/NoteEventRecorder.hpp"
#include "Features/Replays/Recorders/PauseEventRecorder.hpp"
#include "Features/Replays/Recorders/PoseRecorder.hpp"
#include "Features/Replays/Recorders/ScoreEventRecorder.hpp"
#include "Features/Replays/Recorders/WallEventRecorder.hpp"
#include "Features/Replays/Recorders/HsvConfigRecorder.hpp"
#include "Data/Private/Settings.hpp"
#include "Services/ReplayService.hpp"
#include <System/Action.hpp>
#include <beatsaber-hook/shared/hooking.hpp>
#include <custom-types/shared/delegate.hpp>
#include "logging.hpp"

using namespace ScoreSaber::ReplaySystem;
using namespace ScoreSaber::Services;
using namespace ScoreSaber::Data::Private;

DEFINE_TYPE(ScoreSaber::ReplaySystem::Recorders, MainRecorder);

namespace ScoreSaber::ReplaySystem::Recorders
{
    void MainRecorder::ctor(PoseRecorder* poseRecorder, MetadataRecorder* metadataRecorder, NoteEventRecorder* noteEventRecorder, ScoreEventRecorder* scoreEventRecorder, HeightEventRecorder* heightEventRecorder, EnergyEventRecorder* energyEventRecorder, PauseEventRecorder* pauseEventRecorder, WallEventRecorder* wallEventRecorder, HsvConfigRecorder* hsvConfigRecorder, ScoreSaber::Features::Live::Replay::LiveReplayStreamingService* liveReplayStreamingService, Zenject::DiContainer* container)
    {
        INVOKE_CTOR();
        _poseRecorder = poseRecorder;
        _metadataRecorder = metadataRecorder;
        _noteEventRecorder = noteEventRecorder;
        _scoreEventRecorder = scoreEventRecorder;
        _heightEventRecorder = heightEventRecorder;
        _energyEventRecorder = energyEventRecorder;
        _pauseEventRecorder = pauseEventRecorder;
        _wallEventRecorder = wallEventRecorder;
        _hsvConfigRecorder = hsvConfigRecorder;
        _liveReplayStreamingService = liveReplayStreamingService;
        auto gamePause = container->TryResolve<GlobalNamespace::IGamePause*>();
        _gamePause = gamePause ? i2c::try_cast<GlobalNamespace::GamePause*>(gamePause) : nullptr;
        _audioTimeSyncController = container->TryResolve<GlobalNamespace::AudioTimeSyncController*>();
    }

    void MainRecorder::Initialize() {
        ReplayService::NewPlayStarted(this);
        _hsvConfig = Settings::shareHsvProfiles ? _hsvConfigRecorder->Export() : std::vector<char>();
        _liveReplayStreamingService->Begin(_metadataRecorder->Export(), _hsvConfig);
        if (_gamePause) {
            didPauseDelegate = { &MainRecorder::GamePause_didPauseEvent, this };
            didResumeDelegate = { &MainRecorder::GamePause_didResumeEvent, this };
            _gamePause->___didPauseEvent += didPauseDelegate;
            _gamePause->___didResumeEvent += didResumeDelegate;
        }
    }

    void MainRecorder::Dispose() {
        if (_gamePause) {
            if (didPauseDelegate) {
                _gamePause->___didPauseEvent -= didPauseDelegate;
            }
            if (didResumeDelegate) {
                _gamePause->___didResumeEvent -= didResumeDelegate;
            }
        }

        didPauseDelegate->clear();
        didResumeDelegate->clear();
    }

    void MainRecorder::GamePause_didPauseEvent() {
        _liveReplayStreamingService->SetPaused(true, CurrentSongTime());
    }

    void MainRecorder::GamePause_didResumeEvent() {
        _liveReplayStreamingService->SetPaused(false, CurrentSongTime());
    }

    float MainRecorder::CurrentSongTime() {
        return _audioTimeSyncController ? _audioTimeSyncController->songTime : 0.0f;
    }

    bool MainRecorder::HasRecordedData() const
    {
        return _poseRecorder && _poseRecorder->PoseCount() > 0;
    }

    std::shared_ptr<ReplayFile> MainRecorder::ExportCurrentReplay()
    {
        return BuildReplayFile(_pauseEventRecorder->Export());
    }

    std::shared_ptr<ReplayFile> MainRecorder::Snapshot()
    {
        return BuildReplayFile(_pauseEventRecorder->Snapshot());
    }

    std::shared_ptr<ReplayFile> MainRecorder::BuildReplayFile(vector<PauseEvent> pauseKeyframes)
    {
        std::shared_ptr<Metadata> metadata = _metadataRecorder->Export();
        vector<VRPoseGroup> poseKeyFrames = _poseRecorder->Export();
        vector<HeightEvent> heightKeyframes = _heightEventRecorder->Export();
        vector<NoteEvent> noteKeyframes = _noteEventRecorder->Export();
        vector<ScoreEvent> scoreKeyframes = _scoreEventRecorder->ExportScoreKeyframes();
        vector<ComboEvent> comboKeyframes = _scoreEventRecorder->ExportComboKeyframes();
        vector<MultiplierEvent> multiplierKeyframes = _scoreEventRecorder->ExportMultiplierKeyframes();
        vector<EnergyEvent> energyKeyframes = _energyEventRecorder->Export();
        auto file = std::make_shared<ReplayFile>(metadata, poseKeyFrames, heightKeyframes, noteKeyframes, scoreKeyframes, comboKeyframes, multiplierKeyframes, energyKeyframes);
        file->pauseKeyframes = std::move(pauseKeyframes);
        file->wallKeyframes = _wallEventRecorder->Export();
        file->hsvConfig = _hsvConfig;
        return file;
    }

    void MainRecorder::StopRecording() {
        _poseRecorder->StopRecording();
    }
} // namespace ScoreSaber::ReplaySystem::Recorders