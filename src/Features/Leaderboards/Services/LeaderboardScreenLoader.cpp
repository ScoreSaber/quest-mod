#include "Features/Leaderboards/Services/LeaderboardScreenLoader.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"
#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/LeaderboardQuery.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <unordered_set>
#include <utility>

using namespace GlobalNamespace;

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::Services, LeaderboardScreenLoader);

namespace ScoreSaber::Features::Leaderboards::Services
{
    namespace
    {
        constexpr int PageSize = 10;
        constexpr int OnlinePlayerPlaysFetchLimit = 100;

        std::string GetRankedStatusText(const Data::LeaderboardDetails& leaderboardInfo)
        {
            if (leaderboardInfo.status == Data::LeaderboardStatus::Ranked)
            {
                return leaderboardInfo.positiveModifiers ? "Ranked (DA = +0.02, GN +0.04)" : "Ranked (modifiers disabled)";
            }

            if (leaderboardInfo.status == Data::LeaderboardStatus::Qualified)
            {
                return "Qualified";
            }

            if (leaderboardInfo.status == Data::LeaderboardStatus::Loved)
            {
                return "Loved";
            }

            return "Unranked";
        }

        int GetPlayerScoreIndex(const std::vector<Data::Score>& scores, const std::string& playerId)
        {
            for (int i = 0; i < static_cast<int>(scores.size()); i++)
            {
                if (scores[i].leaderboardPlayerInfo.id == playerId)
                {
                    return i;
                }
            }
            return -1;
        }

        bool CanPageScopeValue(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry)
        {
            return scope != PlatformLeaderboardsModel::ScoresScope::AroundPlayer || filterAroundCountry;
        }

        std::optional<double> ResolvePlayAccuracyPercent(
            const Data::Score& score,
            std::optional<double> cachedPartialAccuracy,
            double fallbackFullMapAccuracy,
            const std::shared_ptr<BeatmapScoreTimeline>& timeline,
            int fullMapMaxScore)
        {
            auto outcome = Core::Gameplay::FromString(score.playOutcome);
            if (outcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear)
            {
                if (cachedPartialAccuracy.has_value())
                {
                    return *cachedPartialAccuracy * 100.0;
                }

                if (auto computed = BeatmapScoreTimelineService::ComputePartialAccuracy(score, timeline); computed.has_value())
                {
                    return *computed * 100.0;
                }
            }

            if (fallbackFullMapAccuracy > 0.0)
            {
                return fallbackFullMapAccuracy * 100.0;
            }

            return fullMapMaxScore > 0 ? std::nullopt : std::optional<double>(0.0);
        }

        Data::LeaderboardPlayer MergePlayerSummaries(const Data::LeaderboardPlayer& primary, const Data::Player* fallback)
        {
            if (!fallback)
            {
                return primary;
            }

            Data::LeaderboardPlayer merged = primary;
            if (!merged.id.has_value() || merged.id->empty())
            {
                merged.id = fallback->id;
            }
            if (!merged.name.has_value() || merged.name->empty())
            {
                merged.name = fallback->name;
            }
            if (!merged.country.has_value() || merged.country->empty())
            {
                merged.country = fallback->country;
            }
            if (!merged.role.has_value() || merged.role->empty())
            {
                merged.role = fallback->role;
            }
            if (merged.profilePicture.empty())
            {
                merged.profilePicture = fallback->profilePicture;
            }
            if (merged.permissions == 0)
            {
                merged.permissions = fallback->permissions;
            }
            return merged;
        }

        void EnsurePlayerSummaryPopulated(Data::Score& score, const Data::LeaderboardPlayer& fallback)
        {
            auto& p = score.leaderboardPlayerInfo;
            if (!p.id.has_value() || p.id->empty()) p.id = fallback.id;
            if (!p.name.has_value() || p.name->empty()) p.name = fallback.name;
            if (p.profilePicture.empty()) p.profilePicture = fallback.profilePicture;
            if (!p.country.has_value() || p.country->empty()) p.country = fallback.country;
            if (!p.role.has_value() || p.role->empty()) p.role = fallback.role;
            if (p.permissions == 0) p.permissions = fallback.permissions;
        }

        Data::LeaderboardPlayer BuildLocalPlayerSummary(
            const std::vector<Data::PlayerPlay>& onlinePlays,
            Features::Players::Services::LocalPlayerPanelSession* panelSession,
            Features::Players::Services::GameSessionService* gameSessionService)
        {
            const Data::Player* panelProfile = nullptr;
            std::optional<Data::Player> panelProfileCopy;
            if (panelSession)
            {
                auto panelState = panelSession->CurrentState();
                if (panelState.player.has_value())
                {
                    panelProfileCopy = panelState.player;
                    panelProfile = &*panelProfileCopy;
                }
            }

            for (const auto& play : onlinePlays)
            {
                if (play.score.leaderboardPlayerInfo.name.has_value() && !play.score.leaderboardPlayerInfo.name->empty())
                {
                    return MergePlayerSummaries(play.score.leaderboardPlayerInfo, panelProfile);
                }
            }

            if (panelProfile && !panelProfile->name.empty())
            {
                Data::LeaderboardPlayer player;
                player.id = panelProfile->id;
                player.name = panelProfile->name;
                player.profilePicture = panelProfile->profilePicture;
                player.country = panelProfile->country;
                player.role = panelProfile->role;
                player.permissions = panelProfile->permissions;
                return player;
            }

            Data::LeaderboardPlayer fallback;
            if (gameSessionService)
            {
                auto session = gameSessionService->GetGameSession();
                fallback.id = session.has_value() && !session->playerId.empty() ? session->playerId : gameSessionService->GetLocalPlayerId();
                if (session.has_value() && !session->playerName.empty())
                {
                    fallback.name = Paper::StringConvert::from_utf8(session->playerName);
                }
            }
            if (panelProfile)
            {
                fallback = MergePlayerSummaries(fallback, panelProfile);
            }
            return fallback;
        }

        Data::LeaderboardDetails CreateLocalLeaderboardDetails(
            BeatmapLevel* beatmapLevel,
            const std::string& songHash,
            int difficulty,
            const std::string& gameMode,
            int maxScore)
        {
            Data::LeaderboardDetails details;
            details.id = 0;
            details.songHash = songHash;
            details.difficulty = difficulty;
            details.gameMode = gameMode;
            details.maxScore = maxScore;
            details.status = Data::LeaderboardStatus::Unranked;
            if (beatmapLevel)
            {
                details.songName = beatmapLevel->songName ? static_cast<std::string>(beatmapLevel->songName) : "";
                details.songSubName = beatmapLevel->songSubName ? static_cast<std::string>(beatmapLevel->songSubName) : "";
                details.songAuthorName = beatmapLevel->songAuthorName ? static_cast<std::string>(beatmapLevel->songAuthorName) : "";
                if (beatmapLevel->allMappers)
                {
                    std::string mappers;
                    for (auto mapper : beatmapLevel->allMappers)
                    {
                        if (!mapper) continue;
                        if (!mappers.empty()) mappers += ", ";
                        mappers += static_cast<std::string>(mapper);
                    }
                    details.levelAuthorName = std::move(mappers);
                }
            }
            return details;
        }

        bool ComparePlayerPlays(const Data::ScoreMap& a, const Data::ScoreMap& b, Data::PlayerPlaysViewOptions options)
        {
            int64_t timeA = Features::LocalPlays::Domain::ParseIsoTimestampSeconds(a.score.timeSet);
            int64_t timeB = Features::LocalPlays::Domain::ParseIsoTimestampSeconds(b.score.timeSet);

            if (options.sortField == Data::PlayerPlaysSortField::Accuracy)
            {
                if (a.accuracy != b.accuracy)
                {
                    return options.sortDescending ? (a.accuracy > b.accuracy) : (a.accuracy < b.accuracy);
                }
                if (timeA != timeB)
                {
                    return timeA > timeB;
                }
            }
            else
            {
                if (timeA != timeB)
                {
                    return options.sortDescending ? (timeA > timeB) : (timeA < timeB);
                }
                if (a.accuracy != b.accuracy)
                {
                    return a.accuracy > b.accuracy;
                }
            }

            return a.score.modifiedScore > b.score.modifiedScore;
        }

        Data::LeaderboardScreenState BuildPlayerPlaysState(
            const PlayerPlaysSnapshot& snapshot,
            int page,
            Data::PlayerPlaysViewOptions options)
        {
            std::vector<Data::ScoreMap> filtered;
            filtered.reserve(snapshot.allPlays.size());
            for (const auto& play : snapshot.allPlays)
            {
                if (options.filter.Matches(Core::Gameplay::FromString(play.score.playOutcome)))
                {
                    filtered.push_back(play);
                }
            }

            std::stable_sort(filtered.begin(), filtered.end(), [options](const Data::ScoreMap& a, const Data::ScoreMap& b) {
                return ComparePlayerPlays(a, b, options);
            });

            int skip = std::max(0, (page - 1) * PageSize);
            std::vector<Data::ScoreMap> pageItems;
            for (int i = skip; i < static_cast<int>(filtered.size()) && static_cast<int>(pageItems.size()) < PageSize; ++i)
            {
                pageItems.push_back(filtered[i]);
            }

            Data::LeaderboardMap leaderboardMap(snapshot.infoMap, pageItems);
            Data::InternalLeaderboard internalLeaderboard;
            internalLeaderboard.leaderboardMap = std::move(leaderboardMap);
            std::string rankedStatus = GetRankedStatusText(snapshot.infoMap.leaderboard);

            if (pageItems.empty())
            {
                bool hasFilteredOutPlays = !snapshot.allPlays.empty() && filtered.empty();
                std::string emptyMessage;
                if (snapshot.allPlays.empty())
                {
                    emptyMessage = "No plays recorded on this leaderboard yet";
                }
                else if (options.filter.EnabledCount() == 0)
                {
                    emptyMessage = "All play filters are disabled";
                }
                else if (hasFilteredOutPlays)
                {
                    emptyMessage = "No plays match the selected filters";
                }
                else
                {
                    emptyMessage = "No more plays on this page";
                }

                return Data::LeaderboardScreenState::Failed(
                    Data::LeaderboardScreenStatus::Empty,
                    emptyMessage,
                    true,
                    std::move(internalLeaderboard),
                    rankedStatus,
                    page > 1,
                    false,
                    PlatformLeaderboardsModel::ScoresScope::AroundPlayer,
                    false,
                    true,
                    options,
                    hasFilteredOutPlays);
            }

            bool canPageUp = page > 1;
            bool canPageDown = skip + static_cast<int>(pageItems.size()) < static_cast<int>(filtered.size());
            return Data::LeaderboardScreenState::Loaded(
                std::move(internalLeaderboard),
                -1,
                rankedStatus,
                canPageUp,
                canPageDown,
                PlatformLeaderboardsModel::ScoresScope::AroundPlayer,
                false,
                true,
                options,
                skip + 1);
        }

        Data::LeaderboardScreenState CreateLoadedState(
            Data::InternalLeaderboard internalLeaderboard,
            PlatformLeaderboardsModel::ScoresScope scope,
            bool filterAroundCountry,
            int page,
            const std::string& playerId,
            Data::PlayerPlaysViewOptions playerPlaysOptions)
        {
            bool canPage = CanPageScopeValue(scope, filterAroundCountry);
            if (internalLeaderboard.leaderboardNotFound)
            {
                return Data::LeaderboardScreenState::Failed(
                    Data::LeaderboardScreenStatus::NoLeaderboard,
                    "Play this level to create a ScoreSaber leaderboard",
                    true,
                    std::nullopt,
                    "Unranked",
                    false,
                    false,
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions);
            }

            if (!internalLeaderboard.leaderboard.has_value())
            {
                std::string errorText = "No scores on this leaderboard, be the first! 0x1";
                if (internalLeaderboard.leaderboardItems && internalLeaderboard.leaderboardItems->Count > 0 && internalLeaderboard.leaderboardItems->get_Item(0))
                {
                    errorText = std::string(internalLeaderboard.leaderboardItems->get_Item(0)->playerName);
                }

                return Data::LeaderboardScreenState::Failed(
                    Data::LeaderboardScreenStatus::Error,
                    errorText,
                    false,
                    std::move(internalLeaderboard),
                    "",
                    canPage && page > 1,
                    canPage,
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions);
            }

            int playerScoreIndex = GetPlayerScoreIndex(internalLeaderboard.leaderboard->scores.items, playerId);
            std::string rankedStatus = internalLeaderboard.leaderboardMap.has_value()
                ? GetRankedStatusText(internalLeaderboard.leaderboardMap->leaderboardInfo.leaderboard)
                : "";
            int scoreCount = internalLeaderboard.leaderboardMap.has_value()
                ? static_cast<int>(internalLeaderboard.leaderboardMap->scores.size())
                : (internalLeaderboard.leaderboardItems ? internalLeaderboard.leaderboardItems->Count : 0);

            if (scoreCount != 0)
            {
                if (scope == PlatformLeaderboardsModel::ScoresScope::AroundPlayer && playerScoreIndex == -1 && !filterAroundCountry)
                {
                    return Data::LeaderboardScreenState::Failed(
                        Data::LeaderboardScreenStatus::NoPlayerScore,
                        "You haven't set a score on this leaderboard",
                        true,
                        std::move(internalLeaderboard),
                        rankedStatus,
                        false,
                        false,
                        scope,
                        filterAroundCountry,
                        false,
                        playerPlaysOptions);
                }

                return Data::LeaderboardScreenState::Loaded(
                    std::move(internalLeaderboard),
                    playerScoreIndex,
                    rankedStatus,
                    canPage && page > 1,
                    canPage && scoreCount >= PageSize,
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions);
            }

            std::string emptyText = page > 1 ? "No scores on this page" : "No scores on this leaderboard, be the first!";
            return Data::LeaderboardScreenState::Failed(
                Data::LeaderboardScreenStatus::Empty,
                emptyText,
                true,
                std::move(internalLeaderboard),
                rankedStatus,
                canPage && page > 1,
                false,
                scope,
                filterAroundCountry,
                false,
                playerPlaysOptions);
        }

        LoadResult Result(Data::LeaderboardScreenState state, int maxScore = 0)
        {
            LoadResult result;
            result.state = std::move(state);
            result.maxScore = maxScore;
            return result;
        }
    }

    bool PlayerPlaysSnapshot::Matches(BeatmapKey beatmapKey, const std::string& id) const
    {
        std::string keyLevel = beatmapKey.levelId ? static_cast<std::string>(beatmapKey.levelId) : "";
        std::string keyChar = beatmapKey.beatmapCharacteristic && beatmapKey.beatmapCharacteristic->serializedName
            ? static_cast<std::string>(beatmapKey.beatmapCharacteristic->serializedName)
            : "";
        return levelId == keyLevel &&
               difficulty == static_cast<int>(beatmapKey.difficulty) &&
               characteristic == keyChar &&
               playerId == id;
    }

    void LeaderboardScreenLoader::ctor(
        ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
        BeatmapScoreTimelineService* timelineService,
        LeaderboardQueryService* leaderboardQueryService,
        Features::Players::Services::GameSessionService* gameSessionService,
        Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession,
        Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
        ReplaySystem::ReplayStorageService* replayStorageService,
        ReplaySystem::RecentReplayCache* recentReplayCache)
    {
        INVOKE_CTOR();
        _maxScoreCache = maxScoreCache;
        _timelineService = timelineService;
        _leaderboardQueryService = leaderboardQueryService;
        _gameSessionService = gameSessionService;
        _localPlayerPanelSession = localPlayerPanelSession;
        _localPlayStore = localPlayStore;
        _replayStorageService = replayStorageService;
        _recentReplayCache = recentReplayCache;
    }

    bool LeaderboardScreenLoader::CanPageScope(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry) const
    {
        return CanPageScopeValue(scope, filterAroundCountry);
    }

    void LeaderboardScreenLoader::InvalidatePlayerPlaysCache()
    {
        std::lock_guard lock(_cacheLock);
        ++_cacheGeneration;
        _cachedPlayerPlays.reset();
    }

    std::optional<Data::LeaderboardScreenState> LeaderboardScreenLoader::TryBuildCachedPlayerPlaysState(
        BeatmapKey beatmapKey,
        int page,
        Data::PlayerPlaysViewOptions options)
    {
        std::shared_ptr<PlayerPlaysSnapshot> snapshot;
        {
            std::lock_guard lock(_cacheLock);
            snapshot = _cachedPlayerPlays;
        }
        if (snapshot && snapshot->Matches(beatmapKey, GetPlayerId()))
        {
            return BuildPlayerPlaysState(*snapshot, page, options);
        }
        return std::nullopt;
    }

    void LeaderboardScreenLoader::Load(
        BeatmapLevel* beatmapLevel,
        BeatmapKey beatmapKey,
        PlatformLeaderboardsModel::ScoresScope scope,
        int page,
        bool filterAroundCountry,
        bool viewingPlayerPlays,
        Data::PlayerPlaysViewOptions playerPlaysOptions,
        std::function<void(LoadResult)> finished)
    {
        if (!ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(beatmapKey))
        {
            std::string errorText = ScoreSaber::Utils::ScoreSaberBeatmapKey::IsWip(beatmapKey)
                ? "ScoreSaber doesn't support WIP levels"
                : "ScoreSaber doesn't support this level";
            finished(Result(Data::LeaderboardScreenState::Failed(
                Data::LeaderboardScreenStatus::Error,
                errorText,
                false,
                std::nullopt,
                "",
                false,
                false,
                scope,
                filterAroundCountry,
                viewingPlayerPlays,
                playerPlaysOptions)));
            return;
        }

        if (viewingPlayerPlays && scope == PlatformLeaderboardsModel::ScoresScope::AroundPlayer && !filterAroundCountry)
        {
            LoadPlayerPlays(beatmapLevel, beatmapKey, page, playerPlaysOptions, std::move(finished));
            return;
        }

        bool requiresAuth = filterAroundCountry || scope != PlatformLeaderboardsModel::ScoresScope::Global;
        auto loginStatus = _gameSessionService->GetStatus();
        if (requiresAuth)
        {
            if (loginStatus == ScoreSaber::Services::PlayerService::LoginStatus::Unpaired)
            {
                finished(Result(Data::LeaderboardScreenState::Failed(
                    Data::LeaderboardScreenStatus::Error,
                    "Sign in to ScoreSaber to view this scope",
                    false,
                    std::nullopt,
                    "",
                    false,
                    false,
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions)));
                return;
            }
            if (loginStatus == ScoreSaber::Services::PlayerService::LoginStatus::Error)
            {
                finished(Result(Data::LeaderboardScreenState::Failed(
                    Data::LeaderboardScreenStatus::Error,
                    "Could not connect to ScoreSaber — tap Retry above",
                    false,
                    std::nullopt,
                    "",
                    false,
                    false,
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions)));
                return;
            }
            if (loginStatus != ScoreSaber::Services::PlayerService::LoginStatus::Success)
            {
                _gameSessionService->EnsureAuthenticated(false, [](ScoreSaber::Services::PlayerService::LoginStatus) {});
                finished(Result(Data::LeaderboardScreenState::Loading(
                    page,
                    CanPageScope(scope, filterAroundCountry),
                    scope,
                    filterAroundCountry,
                    false,
                    playerPlaysOptions)));
                return;
            }
        }
        else if (loginStatus == ScoreSaber::Services::PlayerService::LoginStatus::None)
        {
            _gameSessionService->EnsureAuthenticated(false, [](ScoreSaber::Services::PlayerService::LoginStatus) {});
        }

        SafePtr<LeaderboardScreenLoader> self(this);
        SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);
        SafeValueType<BeatmapKey> beatmapKeySafe(beatmapKey);
        std::string playerId = GetPlayerId();
        _maxScoreCache->GetMaxScore(
            beatmapLevelSafe.ptr(),
            *beatmapKeySafe,
            gc_aware_function([self, beatmapLevelSafe, beatmapKeySafe, scope, page, filterAroundCountry, playerPlaysOptions, finished, playerId](int maxScore) {
                if (!self)
                {
                    return;
                }
                self->_leaderboardQueryService->GetLeaderboardData(
                    maxScore,
                    beatmapLevelSafe.ptr(),
                    *beatmapKeySafe,
                    scope,
                    page,
                    gc_aware_function([self, scope, filterAroundCountry, page, playerPlaysOptions, finished, playerId, maxScore](Data::InternalLeaderboard internalLeaderboard) {
                        if (self && internalLeaderboard.leaderboardMap.has_value())
                        {
                            self->AttachLocalRecords(*internalLeaderboard.leaderboardMap, playerId);
                        }
                        finished(Result(CreateLoadedState(std::move(internalLeaderboard), scope, filterAroundCountry, page, playerId, playerPlaysOptions), maxScore));
                    }),
                    filterAroundCountry);
            }));
    }

    void LeaderboardScreenLoader::LoadPlayerPlays(
        BeatmapLevel* beatmapLevel,
        BeatmapKey beatmapKey,
        int page,
        Data::PlayerPlaysViewOptions options,
        std::function<void(LoadResult)> finished)
    {
        if (auto cached = TryBuildCachedPlayerPlaysState(beatmapKey, page, options); cached.has_value())
        {
            finished(Result(std::move(*cached)));
            return;
        }

        uint64_t cacheGen = 0;
        {
            std::lock_guard lock(_cacheLock);
            cacheGen = _cacheGeneration;
        }

        SafePtr<LeaderboardScreenLoader> self(this);
        SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);
        SafeValueType<BeatmapKey> beatmapKeySafe(beatmapKey);
        std::string playerId = GetPlayerId();
        std::string songHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(beatmapKey);
        int difficulty = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToDifficultyRating(beatmapKey);
        std::string gameMode = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToGameMode(beatmapKey);
        bool isAuthenticated = _gameSessionService && _gameSessionService->GetStatus() == ScoreSaber::Services::PlayerService::LoginStatus::Success;

        _maxScoreCache->GetMaxScore(
            beatmapLevelSafe.ptr(),
            *beatmapKeySafe,
            gc_aware_function([self, beatmapLevelSafe, beatmapKeySafe, page, options, finished, playerId, songHash, difficulty, gameMode, isAuthenticated, cacheGen](int maxScore) {
                Utils::Async::Run([self, beatmapLevelSafe, beatmapKeySafe, page, options, finished, playerId, songHash, difficulty, gameMode, isAuthenticated, cacheGen, maxScore]() {
                    if (!self)
                    {
                        return;
                    }

                auto localRecords = self->_localPlayStore
                    ? self->_localPlayStore->GetLeaderboardPlays(songHash, difficulty, gameMode, playerId)
                    : std::vector<std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord>>{};

                std::optional<Data::LeaderboardDetails> details;
                std::vector<Data::PlayerPlay> onlinePlays;

                if (isAuthenticated && !playerId.empty())
                {
                    try
                    {
                        Core::Api::ScoreSaberApiClient apiClient;
                        Data::LeaderboardQuery detailsQuery;
                        detailsQuery.songHash = songHash;
                        detailsQuery.gameMode = gameMode;
                        detailsQuery.difficulty = difficulty;
                        details = apiClient.GetLeaderboardDetails(detailsQuery);
                        if (details->id > 0)
                        {
                            auto onlineResult = apiClient.GetPlayerLeaderboardPlays(playerId, details->id, 1, OnlinePlayerPlaysFetchLimit);
                            onlinePlays = std::move(onlineResult.items);
                        }
                    }
                    catch (const std::exception& ex)
                    {
                        INFO("Couldn't fetch online plays for leaderboard {}, showing local plays: {}", songHash, ex.what());
                    }
                }

                if (!details.has_value())
                {
                    details = CreateLocalLeaderboardDetails(beatmapLevelSafe.ptr(), songHash, difficulty, gameMode, maxScore);
                }

                Data::LeaderboardInfoMap infoMap(*details, beatmapLevelSafe.ptr(), *beatmapKeySafe);
                std::unordered_set<std::string> matchedLocalPlayIds;
                std::vector<std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord>> onlineMatches(onlinePlays.size());
                bool needsTimeline = false;

                for (size_t i = 0; i < onlinePlays.size(); ++i)
                {
                    const auto& score = onlinePlays[i].score;
                    auto matched = self->_localPlayStore
                        ? self->_localPlayStore->TryFindMatchCached(songHash, difficulty, gameMode, score)
                        : nullptr;
                    onlineMatches[i] = matched;
                    if (matched)
                    {
                        matchedLocalPlayIds.insert(matched->playId);
                    }

                    if (BeatmapScoreTimelineService::NeedsPartialAccuracy(score) &&
                        (!matched || !matched->partialAccuracy.has_value()))
                    {
                        needsTimeline = true;
                    }
                }

                if (!needsTimeline)
                {
                    for (const auto& record : localRecords)
                    {
                        if (record &&
                            matchedLocalPlayIds.find(record->playId) == matchedLocalPlayIds.end() &&
                            record->playOutcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear &&
                            !record->partialAccuracy.has_value() &&
                            record->playOutcomeTime > 0.0)
                        {
                            needsTimeline = true;
                            break;
                        }
                    }
                }

                std::shared_ptr<BeatmapScoreTimeline> timeline;
                if (needsTimeline && self->_timelineService)
                {
                    timeline = self->_timelineService->GetTimelineBlocking(beatmapLevelSafe.ptr(), *beatmapKeySafe);
                }

                std::vector<Data::ScoreMap> merged;
                merged.reserve(onlinePlays.size() + localRecords.size());
                auto localPlayerSummary = BuildLocalPlayerSummary(onlinePlays, self->_localPlayerPanelSession, self->_gameSessionService);

                for (size_t i = 0; i < onlinePlays.size(); ++i)
                {
                    Data::Score score = onlinePlays[i].score;
                    EnsurePlayerSummaryPopulated(score, localPlayerSummary);
                    auto matched = onlineMatches[i];
                    bool hasLocalReplay = (matched && self->_localPlayStore && self->_localPlayStore->HasReplay(matched.get())) ||
                                          (self->_recentReplayCache && self->_recentReplayCache->Has(*details, score));
                    double fallbackAcc = onlinePlays[i].displayAccuracy;
                    auto accuracyPercent = ResolvePlayAccuracyPercent(
                        score,
                        matched ? matched->partialAccuracy : std::nullopt,
                        fallbackAcc,
                        timeline,
                        maxScore);
                    merged.emplace_back(
                        std::move(score),
                        infoMap,
                        maxScore,
                        self->_replayStorageService,
                        accuracyPercent,
                        std::move(matched),
                        true,
                        hasLocalReplay);
                }

                for (const auto& record : localRecords)
                {
                    if (!record || matchedLocalPlayIds.find(record->playId) != matchedLocalPlayIds.end())
                    {
                        continue;
                    }

                    bool hasReplay = self->_localPlayStore && self->_localPlayStore->HasReplay(record.get());
                    Data::Score score = record->ToLeaderboardScore(&localPlayerSummary, hasReplay);
                    auto accuracyPercent = ResolvePlayAccuracyPercent(
                        score,
                        record->partialAccuracy,
                        record->fullMapAccuracy,
                        timeline,
                        maxScore);
                    merged.emplace_back(
                        std::move(score),
                        infoMap,
                        maxScore,
                        self->_replayStorageService,
                        accuracyPercent,
                        record,
                        true,
                        hasReplay);
                }

                auto snapshot = std::make_shared<PlayerPlaysSnapshot>();
                snapshot->levelId = beatmapKeySafe->levelId ? static_cast<std::string>(beatmapKeySafe->levelId) : "";
                snapshot->difficulty = static_cast<int>(beatmapKeySafe->difficulty);
                snapshot->characteristic = beatmapKeySafe->beatmapCharacteristic && beatmapKeySafe->beatmapCharacteristic->serializedName
                    ? static_cast<std::string>(beatmapKeySafe->beatmapCharacteristic->serializedName)
                    : "";
                snapshot->playerId = playerId;
                snapshot->infoMap = std::move(infoMap);
                snapshot->allPlays = std::move(merged);

                {
                    std::lock_guard lock(self->_cacheLock);
                    if (self->_cacheGeneration == cacheGen)
                    {
                        self->_cachedPlayerPlays = snapshot;
                    }
                }

                finished(Result(BuildPlayerPlaysState(*snapshot, page, options), maxScore));
                });
            }));
    }

    void LeaderboardScreenLoader::AttachLocalRecords(Data::LeaderboardMap& leaderboard, const std::string& playerId)
    {
        if (playerId.empty() || !_localPlayStore)
        {
            return;
        }

        bool hasLocalRow = leaderboard.playerScore.has_value() && leaderboard.playerScore->score.leaderboardPlayerInfo.id == playerId;
        if (!hasLocalRow)
        {
            for (const auto& scoreMap : leaderboard.scores)
            {
                if (scoreMap.score.leaderboardPlayerInfo.id == playerId)
                {
                    hasLocalRow = true;
                    break;
                }
            }
        }

        if (!hasLocalRow)
        {
            return;
        }

        std::string songHash = leaderboard.leaderboardInfo.songHash;
        int difficulty = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToDifficultyRating(leaderboard.leaderboardInfo.beatmapKey);
        std::string gameMode = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToGameMode(leaderboard.leaderboardInfo.beatmapKey);

        if (leaderboard.playerScore.has_value())
        {
            TryAttachLocalRecord(*leaderboard.playerScore, playerId, songHash, difficulty, gameMode);
        }
        for (auto& scoreMap : leaderboard.scores)
        {
            TryAttachLocalRecord(scoreMap, playerId, songHash, difficulty, gameMode);
        }
    }

    void LeaderboardScreenLoader::TryAttachLocalRecord(
        Data::ScoreMap& scoreMap,
        const std::string& playerId,
        const std::string& songHash,
        int difficulty,
        const std::string& gameMode)
    {
        if (scoreMap.score.leaderboardPlayerInfo.id != playerId || !_localPlayStore)
        {
            return;
        }

        auto record = _localPlayStore->TryFindMatch(songHash, difficulty, gameMode, scoreMap.score);
        if (!record)
        {
            return;
        }

        scoreMap.localRecord = record;
        if (_localPlayStore->HasReplay(record.get()))
        {
            scoreMap.hasLocalReplay = true;
            scoreMap.score.hasReplay = true;
        }
    }

    std::string LeaderboardScreenLoader::GetPlayerId() const
    {
        if (!_gameSessionService)
        {
            return {};
        }
        auto session = _gameSessionService->GetGameSession();
        return session.has_value() && !session->playerId.empty() ? session->playerId : _gameSessionService->GetLocalPlayerId();
    }
}
