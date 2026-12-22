#pragma once
#include <System/Object.hpp>

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Configuration/SettingsService.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Utils/Event.hpp"

#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::LocalPlays::Services, LocalPlayStore, System::Object)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Configuration::SettingsService*, _settings);
    DECLARE_CTOR(ctor, ScoreSaber::Core::Configuration::SettingsService* settings);

  public:
    ScoreSaber::Utils::Event<std::shared_ptr<Domain::LocalPlayRecord>> PlaySaved;

    std::shared_ptr<Domain::LocalPlayRecord> SavePlay(const Domain::LocalPlaySaveRequest& request);
    void MarkUploaded(const std::shared_ptr<Domain::LocalPlayRecord>& record);

    std::vector<std::shared_ptr<Domain::LocalPlayRecord>> GetLeaderboardPlays(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const std::string& playerId = "");

    std::shared_ptr<Domain::LocalPlayRecord> TryFindMatch(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const Data::Score& score);

    std::shared_ptr<Domain::LocalPlayRecord> TryFindMatchCached(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const Data::Score& score);

    bool HasReplay(const Domain::LocalPlayRecord* record) const;
    bool HasCachedStats(const Domain::LocalPlayRecord* record) const;
    bool HasStats(const Domain::LocalPlayRecord* record) const;

    std::optional<Core::Api::Generated::ScoreStatsResponse> ReadCachedStats(const Domain::LocalPlayRecord* record);
    std::optional<Core::Api::Generated::ScoreStatsResponse> ResolveScoreStats(
        const Data::Score* score,
        const std::shared_ptr<Domain::LocalPlayRecord>& localRecord);
    std::optional<std::vector<char>> ReadReplay(const Domain::LocalPlayRecord* record);
    std::optional<Core::Api::Generated::ScoreStatsResponse> ReadOrComputeStats(
        const std::shared_ptr<Domain::LocalPlayRecord>& record);

  private:
    std::mutex _sync;
    std::unordered_map<std::string, std::vector<std::shared_ptr<Domain::LocalPlayRecord>>> _leaderboardCache;

    std::string LocalPlaysRoot() const;
    std::string LeaderboardsDir() const;
    std::string StatsDir() const;
    std::string LegacyPlayReplaysDir() const;
    std::string ResolveReplayPath(const Domain::LocalPlayRecord* record) const;
    bool TryWriteStatsBlob(const std::string& statsFileName, const Core::Api::Generated::ScoreStatsResponse& stats);
    std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& LoadLeaderboardLocked(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode);
    void PersistCachedLeaderboardLocked(const Domain::LocalPlayRecord& record);
    void PersistLeaderboardLocked(
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode,
        const std::vector<std::shared_ptr<Domain::LocalPlayRecord>>& plays);
};
