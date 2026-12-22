#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Format/ReplayFile.hpp"
#include "Utils/SafePtr.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/GameplayModifiers.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <memory>
#include <mutex>
#include <optional>
#include <string>

namespace ScoreSaber::ReplaySystem
{
    struct PendingReplayLaunch
    {
        std::shared_ptr<Data::Private::ReplayFile> replayFile;
        SafePtr<GlobalNamespace::BeatmapLevel> beatmapLevel;
        SafeValueType<GlobalNamespace::BeatmapKey> beatmapKey;
        std::string modifiers;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem, PendingReplayLaunchService, System::Object)
{
    DECLARE_CTOR(ctor);

  public:
    void Queue(
        std::shared_ptr<Data::Private::ReplayFile> replayFile,
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        std::string modifiers);

    std::shared_ptr<PendingReplayLaunch> TryTake();

  private:
    std::mutex _sync;
    std::shared_ptr<PendingReplayLaunch> _pending;
};
