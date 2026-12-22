#pragma once
#include <System/Object.hpp>

#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"

#include <GlobalNamespace/BeatmapDataLoader.hpp>
#include <GlobalNamespace/BeatmapDifficulty.hpp>
#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/BeatmapLevelsEntitlementModel.hpp>
#include <GlobalNamespace/BeatmapLevelsModel.hpp>
#include <GlobalNamespace/IReadonlyBeatmapData.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ScoreSaber::Features::Leaderboards::Services
{
    struct ResolvedBeatmapMap
    {
        GlobalNamespace::BeatmapLevel* level = nullptr;
        GlobalNamespace::BeatmapKey key;
    };

    class BeatmapScoreTimeline
    {
      public:
        BeatmapScoreTimeline() = default;
        BeatmapScoreTimeline(std::vector<float> times, std::vector<int> cumulativeMaxScore);

        int FullMapMaxScore() const;
        int GetMaxScoreAtTime(float songTime, int observedRawScore = 0) const;

        static std::shared_ptr<BeatmapScoreTimeline> FromBeatmapData(GlobalNamespace::IReadonlyBeatmapData* beatmapData);

      private:
        static constexpr float EarlyCutWindowSeconds = 0.25f;

        std::vector<float> _times;
        std::vector<int> _cumulativeMaxScore;

        static int UpperBound(const std::vector<float>& values, float target);
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::Services, BeatmapScoreTimelineService, System::Object)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapLevelsModel*, _beatmapLevelsModel);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapDataLoader*, _beatmapDataLoader);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapLevelsEntitlementModel*, _beatmapLevelsEntitlementModel);

    DECLARE_CTOR(
        ctor,
        GlobalNamespace::BeatmapLevelsModel* beatmapLevelsModel,
        GlobalNamespace::BeatmapDataLoader* beatmapDataLoader,
        GlobalNamespace::BeatmapLevelsEntitlementModel* beatmapLevelsEntitlementModel);

  public:
    void GetTimeline(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        std::function<void(std::shared_ptr<BeatmapScoreTimeline>)> callback);

    std::shared_ptr<BeatmapScoreTimeline> GetTimelineBlocking(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey);

    std::shared_ptr<BeatmapScoreTimeline> GetTimelineBlocking(
        const std::string& songHash,
        GlobalNamespace::BeatmapDifficulty difficulty,
        const std::string& characteristic);

    std::optional<double> ComputePartialAccuracy(
        const Data::Score& score,
        const Data::LeaderboardDetails& leaderboard);

    static std::optional<double> ComputePartialAccuracy(
        const Data::Score& score,
        const std::shared_ptr<BeatmapScoreTimeline>& timeline);

    static bool NeedsPartialAccuracy(const Data::Score& score);

    std::optional<ResolvedBeatmapMap> ResolveMap(
        const std::string& songHash,
        GlobalNamespace::BeatmapDifficulty difficulty,
        const std::string& characteristic) const;

  private:
    std::mutex _cacheLock;
    std::unordered_map<std::string, std::shared_ptr<BeatmapScoreTimeline>> _cache;
};
