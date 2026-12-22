#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"
#include "Features/Replays/UI/ReplayTimelineData.hpp"

#include <System/zzzz__Object_def.hpp>
#include <Zenject/ITickable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::ReplaySystem::UI,
    ReplayLoop,
    System::Object,
    Zenject::ITickable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController*, _timeSync);
    DECLARE_INSTANCE_FIELD_PRIVATE(ReplayTimelineData*, _timeline);
    DECLARE_CTOR(ctor,
                 ScoreSaber::ReplaySystem::Playback::ReplayTimeSyncController* timeSync,
                 ReplayTimelineData* timeline);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Tick, &::Zenject::ITickable::Tick);

  public:
    bool Active() const { return _active; }
    float Start() const { return _start; }
    float End() const { return _end; }

    void Toggle();
    void SetStart(float time);
    void SetEnd(float time);

  private:
    bool _active = false;
    float _start = 0.0f;
    float _end = 0.0f;
};
