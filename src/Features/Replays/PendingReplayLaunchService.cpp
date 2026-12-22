#include "Utils/SafePtr.hpp"
#include "Features/Replays/PendingReplayLaunchService.hpp"

DEFINE_TYPE(ScoreSaber::ReplaySystem, PendingReplayLaunchService);

namespace ScoreSaber::ReplaySystem
{
    void PendingReplayLaunchService::ctor()
    {
        INVOKE_CTOR();
    }

    void PendingReplayLaunchService::Queue(
        std::shared_ptr<Data::Private::ReplayFile> replayFile,
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        std::string modifiers)
    {
        if (!replayFile || !beatmapLevel)
        {
            return;
        }

        std::lock_guard lock(_sync);
        _pending = std::make_shared<PendingReplayLaunch>(PendingReplayLaunch{
            std::move(replayFile),
            SafePtr<GlobalNamespace::BeatmapLevel>(beatmapLevel),
            SafeValueType<GlobalNamespace::BeatmapKey>(beatmapKey),
            std::move(modifiers)});
    }

    std::shared_ptr<PendingReplayLaunch> PendingReplayLaunchService::TryTake()
    {
        std::lock_guard lock(_sync);
        if (!_pending)
        {
            return nullptr;
        }

        auto result = std::move(_pending);
        _pending.reset();
        return result;
    }
}
