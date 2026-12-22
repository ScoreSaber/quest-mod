#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Format/ReplayFile.hpp"
#include "Features/Replays/Playback/PosePlayer.hpp"
#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"

#include <GlobalNamespace/SaberManager.hpp>
#include <System/IDisposable.hpp>
#include <System/zzzz__Object_def.hpp>
#include <UnityEngine/Color.hpp>
#include <Zenject/IInitializable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    ReplayStatsReporter,
    System::Object,
    Zenject::IInitializable*,
    System::IDisposable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Playback::PosePlayer*, _posePlayer);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<GlobalNamespace::SaberManager>, _saberManager);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController*, _timeSync);

    DECLARE_CTOR(ctor,
                 ScoreSaber::ReplaySystem::Playback::PosePlayer* posePlayer,
                 GlobalNamespace::SaberManager* saberManager,
                 ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController* timeSync);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  public:
    int Fps() const { return _fps; }
    UnityEngine::Color FpsColor() const;
    float LeftSaberSpeed() const { return _leftSaberSpeed; }
    float RightSaberSpeed() const { return _rightSaberSpeed; }

  private:
    void OnPoseUpdated(const Data::Private::VRPoseGroup& pose);

    int _fps = 0;
    float _leftSaberSpeed = 0.0f;
    float _rightSaberSpeed = 0.0f;
};
