#include "Features/Replays/UI/ReplayStatsReporter.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Utils/SafePtr.hpp"

#include <GlobalNamespace/Saber.hpp>
#include <GlobalNamespace/SaberMovementData.hpp>

#include <cmath>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayStatsReporter);

namespace ScoreSaber::ReplaySystem::UI
{
    namespace
    {
        float Displayed(float speed)
        {
            return std::round(speed * 10.0f) / 10.0f;
        }
    }

    void ReplayStatsReporter::ctor(
        Playback::PosePlayer* posePlayer,
        GlobalNamespace::SaberManager* saberManager,
        Playback::ReplayTimeSyncController* timeSync)
    {
        INVOKE_CTOR();
        _posePlayer = posePlayer;
        _saberManager = saberManager;
        _timeSync = timeSync;
    }

    void ReplayStatsReporter::Initialize()
    {
        if (!_posePlayer) return;
        SafePtr<ReplayStatsReporter> self(this);
        _posePlayer->AddCallback([self](Data::Private::VRPoseGroup pose) {
            if (self) self->OnPoseUpdated(pose);
        });
    }

    void ReplayStatsReporter::Dispose()
    {
        if (_posePlayer)
        {
            _posePlayer->AddCallback(nullptr);
        }
    }

    UnityEngine::Color ReplayStatsReporter::FpsColor() const
    {
        using namespace Features::Leaderboards::UI;
        return _fps >= 85 ? LeaderboardStyle::Positive : _fps >= 55 ? LeaderboardStyle::Primary : LeaderboardStyle::Negative;
    }

    void ReplayStatsReporter::OnPoseUpdated(const Data::Private::VRPoseGroup& pose)
    {
        float ratio = _timeSync && _timeSync->SpeedRatio() > 0.0f ? 1.0f / _timeSync->SpeedRatio() : 1.0f;
        _fps = pose.FPS;
        if (_saberManager && _saberManager->leftSaber && _saberManager->leftSaber->movementDataForLogic)
        {
            _leftSaberSpeed = Displayed(_saberManager->leftSaber->movementDataForLogic->bladeSpeed * ratio);
        }
        if (_saberManager && _saberManager->rightSaber && _saberManager->rightSaber->movementDataForLogic)
        {
            _rightSaberSpeed = Displayed(_saberManager->rightSaber->movementDataForLogic->bladeSpeed * ratio);
        }
    }
}
