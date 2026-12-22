#include "Features/ScoreSubmission/Services/ScoreSubmissionWorkflow.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Gameplay/ScoreSaberGameplayModifiers.hpp"
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Leaderboards/Services/MaxScoreCache.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"
#include "Services/ReplayService.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "Utils/SafePtr.hpp"
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include <GlobalNamespace/OVRPlugin.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <fmt/format.h>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <future>
#include <optional>
#include <thread>

using namespace GlobalNamespace;
using namespace ScoreSaber::Data::Private;

DEFINE_TYPE(ScoreSaber::Features::ScoreSubmission::Services, ScoreSubmissionWorkflow);

namespace ScoreSaber::Features::ScoreSubmission::Services
{
    namespace
    {
        constexpr int MaxUploadAttempts = 3;
        constexpr std::chrono::minutes StaleGameSessionAge{30};

        std::string ToLower(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
                return static_cast<char>(std::tolower(character));
            });
            return value;
        }

        bool ContainsMessage(const ScoreUploadResult& result, const std::string& value)
        {
            std::string message = result.error.has_value() && !result.error->message.empty()
                ? result.error->message
                : result.message;
            return ToLower(message).find(value) != std::string::npos;
        }

        bool IsUploadTrustError(const ScoreUploadResult& result)
        {
            return ContainsMessage(result, "upload protocol") || ContainsMessage(result, "upload trust");
        }

        bool IsNonceError(const ScoreUploadResult& result)
        {
            return ContainsMessage(result, "nonce");
        }

        bool IsAuthenticationError(const ScoreUploadResult& result)
        {
            long statusCode = result.error.has_value() ? result.error->statusCode : 0;
            return statusCode == 401 || statusCode == 403 ||
                   ContainsMessage(result, "unauthorized") ||
                   ContainsMessage(result, "forbidden") ||
                   ContainsMessage(result, "authentication") ||
                   ContainsMessage(result, "session");
        }

        bool IsRetryable(const ScoreUploadResult& result)
        {
            long statusCode = result.error.has_value() ? result.error->statusCode : 0;
            return statusCode == 0 || statusCode >= 500 || IsUploadTrustError(result) || IsNonceError(result) || IsAuthenticationError(result);
        }

        float GetPlayOutcomeTime(LevelCompletionResults* levelCompletionResults, float playOutcomeTime, float recordedFailTime)
        {
            if (levelCompletionResults->levelEndStateType == LevelCompletionResults::LevelEndStateType::Failed && recordedFailTime > 0.0f)
            {
                return recordedFailTime;
            }

            return playOutcomeTime;
        }

        std::string FriendlyLevelAuthorName(ArrayW<StringW> mappers, ArrayW<StringW> lighters)
        {
            std::vector<std::string> names;
            if (mappers)
            {
                for (auto mapper : mappers)
                {
                    if (mapper) names.push_back(static_cast<std::string>(mapper));
                }
            }
            if (lighters)
            {
                for (auto lighter : lighters)
                {
                    if (lighter) names.push_back(static_cast<std::string>(lighter));
                }
            }

            if (names.empty()) return {};
            if (names.size() == 1) return names.front();

            std::string result;
            for (size_t i = 0; i + 1 < names.size(); ++i)
            {
                result += names[i];
                if (i + 2 < names.size()) result += ", ";
            }
            result += " & " + names.back();
            return result;
        }

        std::string ResolveLocalSongHash(const BeatmapKey& beatmapKey)
        {
            if (auto hash = ScoreSaber::Utils::ScoreSaberBeatmapKey::TryGetSongHash(beatmapKey); hash.has_value())
            {
                return *hash;
            }

            if (!beatmapKey.levelId)
            {
                return {};
            }

            std::string levelId = static_cast<std::string>(beatmapKey.levelId);
            constexpr std::string_view CustomPrefix = "custom_level_";
            if (levelId.rfind(CustomPrefix, 0) == 0)
            {
                return levelId.substr(CustomPrefix.size());
            }
            return levelId;
        }

        std::optional<Features::LocalPlays::Domain::LocalPlaySaveRequest> BuildLocalPlayRequest(
            BeatmapLevel* beatmapLevel,
            const BeatmapKey& beatmapKey,
            LevelCompletionResults* results,
            float outcomeTime,
            std::optional<Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride,
            const ScoreSaber::Services::ReplayService::ReplaySerializationResult& replay,
            Features::Players::Services::GameSessionService* gameSessionService)
        {
            if (!beatmapLevel || !beatmapKey.levelId || !results)
            {
                return std::nullopt;
            }

            std::string songHash = ResolveLocalSongHash(beatmapKey);
            if (songHash.empty())
            {
                return std::nullopt;
            }

            auto outcome = playOutcomeOverride.value_or(Core::Gameplay::FromLevelCompletionResults(results));
            int maxScoreAtOutcome = 0;
            if (replay.replayFile)
            {
                const auto& scoreKeyframes = replay.replayFile->scoreKeyframes;
                for (int i = static_cast<int>(scoreKeyframes.size()) - 1; i >= 0; --i)
                {
                    if (scoreKeyframes[i].ImmediateMaxPossibleScore.has_value() && *scoreKeyframes[i].ImmediateMaxPossibleScore > 0)
                    {
                        maxScoreAtOutcome = *scoreKeyframes[i].ImmediateMaxPossibleScore;
                        break;
                    }
                }
            }

            std::string playerId;
            std::string playerName;
            if (gameSessionService)
            {
                auto session = gameSessionService->GetGameSession();
                playerId = session.has_value() && !session->playerId.empty()
                    ? session->playerId
                    : gameSessionService->GetLocalPlayerId();
                playerName = session.has_value() ? session->playerName : "";
            }

            std::string deviceHmd = fmt::format(
                "standalone_hmd:(ovrplugin):{:s}({:d})",
                StringUtils::stringify_OVRPlugin_SystemHeadset(OVRPlugin::GetSystemHeadsetType()),
                static_cast<int>(OVRPlugin::GetSystemHeadsetType()));
            std::string deviceController = fmt::format(
                "standalone_controller:(ovrplugin):{:s}({:d})",
                StringUtils::stringify_OVRPlugin_Controller(OVRPlugin::GetActiveController()),
                static_cast<int>(OVRPlugin::GetActiveController()));

            Features::LocalPlays::Domain::LocalPlaySaveRequest request;
            request.playerId = std::move(playerId);
            request.playerName = std::move(playerName);
            request.songHash = std::move(songHash);
            request.difficulty = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToDifficultyRating(beatmapKey);
            request.gameMode = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToGameMode(beatmapKey);
            request.songName = beatmapLevel->songName ? static_cast<std::string>(beatmapLevel->songName) : "";
            request.songSubName = beatmapLevel->songSubName ? static_cast<std::string>(beatmapLevel->songSubName) : "";
            request.songAuthorName = beatmapLevel->songAuthorName ? static_cast<std::string>(beatmapLevel->songAuthorName) : "";
            request.levelAuthorName = FriendlyLevelAuthorName(beatmapLevel->allMappers, beatmapLevel->allLighters);
            request.bpm = static_cast<int>(std::llround(beatmapLevel->beatsPerMinute));
            request.unmodifiedScore = results->score.multiplied;
            request.modifiedScore = results->score.modified;
            request.maxScoreAtOutcome = maxScoreAtOutcome;
            request.mods = Core::Gameplay::ScoreSaberGameplayModifiers::ToCodeList(results->gameplayModifiers, results->energy);
            request.badCuts = results->badCutsCount;
            request.missedNotes = results->missedCutsCount;
            request.maxCombo = results->maxCombo;
            request.fullCombo = results->fullCombo;
            request.playOutcome = outcome;
            request.playOutcomeTime = outcomeTime;
            request.deviceHmd = std::move(deviceHmd);
            request.deviceControllerLeft = deviceController;
            request.deviceControllerRight = std::move(deviceController);
            request.serializedReplay = replay.replay;
            return request;
        }

        std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> SavePlayLocallyOnWorker(
            Features::LocalPlays::Domain::LocalPlaySaveRequest request,
            BeatmapLevel* beatmapLevel,
            BeatmapKey beatmapKey,
            int knownFullMapMaxScore,
            Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
            Features::Leaderboards::Services::BeatmapScoreTimelineService* timelineService,
            ScoreSaber::Utils::MaxScoreCache* maxScoreCache)
        {
            if (!localPlayStore)
            {
                return nullptr;
            }

            try
            {
                int fullMapMaxScore = knownFullMapMaxScore;
                if (request.playOutcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear &&
                    request.maxScoreAtOutcome <= 0 &&
                    timelineService &&
                    beatmapLevel)
                {
                    if (auto timeline = timelineService->GetTimelineBlocking(beatmapLevel, beatmapKey))
                    {
                        if (fullMapMaxScore <= 0)
                        {
                            fullMapMaxScore = timeline->FullMapMaxScore();
                        }
                        request.maxScoreAtOutcome = timeline->GetMaxScoreAtTime(
                            static_cast<float>(request.playOutcomeTime),
                            request.unmodifiedScore);
                    }
                }

                if (fullMapMaxScore <= 0 && maxScoreCache && beatmapLevel)
                {
                    auto promise = std::make_shared<std::promise<int>>();
                    auto future = promise->get_future();
                    maxScoreCache->GetMaxScore(beatmapLevel, beatmapKey, [promise](int value) {
                        promise->set_value(value);
                    });
                    fullMapMaxScore = future.get();
                }

                request.fullMapMaxScore = fullMapMaxScore;
                return localPlayStore->SavePlay(request);
            }
            catch (const std::exception& ex)
            {
                ERROR("Failed to save local play record: {}", ex.what());
                return nullptr;
            }
        }

        bool ShouldShowUploadState(Data::InternalLeaderboard const& internalLeaderboard, int multipliedScore, bool visibleUpload)
        {
            if (!visibleUpload)
            {
                return false;
            }

            if (!internalLeaderboard.leaderboard.has_value())
            {
                INFO("Failed to get leaderboard player score before upload");
                return true;
            }

            auto const& leaderboard = internalLeaderboard.leaderboard.value();
            if (!leaderboard.playerScore.has_value())
            {
                INFO("No existing player score, showing upload status");
                return true;
            }

            if (multipliedScore > leaderboard.playerScore.value().modifiedScore)
            {
                INFO("Score beats existing player score, showing upload status");
                return true;
            }

            INFO("Score did not beat existing player score, uploading silently");
            return false;
        }

        void Report(ScoreSubmissionWorkflow::StatusChanged statusChanged, ScoreUploadStatus status, std::string message)
        {
            if (statusChanged)
            {
                ScoreSaber::Utils::Async::Main([statusChanged, status, message = std::move(message)] {
                    statusChanged(ScoreSubmissionStatus::Progress(status, message));
                });
            }
        }

        void Complete(ScoreSubmissionWorkflow::Completed completed, ScoreUploadResult result, bool statusVisible)
        {
            if (completed)
            {
                ScoreSaber::Utils::Async::Main([completed = std::move(completed), result = std::move(result), statusVisible] {
                    completed(result, statusVisible);
                });
            }
        }

        ScoreUploadResult Error(std::string message)
        {
            return ScoreUploadResult::Failure(std::move(message));
        }

        ScoreUploadResult UploadWithRetries(Core::Api::ScoreSaberApiClient& apiClient,
                                            ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                                            std::optional<ScoreSaber::Data::GameSession>& session,
                                            ScoreSaber::Features::ScoreSubmission::Services::ScoreUploadPayloadBuilder* payloadBuilder,
                                            ScoreUploadPayload& payload,
                                            const std::vector<char>& replay,
                                            ScoreSubmissionWorkflow::StatusChanged statusChanged)
        {
            ScoreUploadResult uploadResult = Error("Failed to upload score");
            for (int attempt = 1; attempt <= MaxUploadAttempts; attempt++)
            {
                Report(statusChanged, ScoreUploadStatus::Uploading, "Uploading score...");
                INFO("Uploading score...");
                uploadResult = apiClient.UploadScore(session.value(), payload.encryptedScoreData, payload.uploadVersionHash, replay);
                if (uploadResult.success)
                {
                    INFO("Score uploaded successfully");
                    return uploadResult;
                }

                ERROR("Failed to upload score: {:s}", uploadResult.message.c_str());
                if (uploadResult.error.has_value())
                {
                    INFO("Server response:\nHTTP code {:d}\nContent: {:s}", uploadResult.error->statusCode, uploadResult.error->rawBody.c_str());
                }

                if (attempt < MaxUploadAttempts && IsRetryable(uploadResult))
                {
                    bool shouldRefreshSession = IsUploadTrustError(uploadResult) || IsAuthenticationError(uploadResult);
                    if (shouldRefreshSession && !gameSessionService->RefreshGameSession())
                    {
                        return uploadResult;
                    }

                    if (shouldRefreshSession)
                    {
                        session = gameSessionService->GetGameSession();
                        if (!session.has_value())
                        {
                            return uploadResult;
                        }
                        payload = payloadBuilder->RebuildWithCurrentSession(payload);
                    }

                    Report(statusChanged, ScoreUploadStatus::Retrying, fmt::format("Failed, attempting again ({:d} of {:d} tries...)", attempt, MaxUploadAttempts));
                    ERROR("Score failed to upload, retrying");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                }
            }

            return uploadResult;
        }

        void UploadScore(Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
                         Features::Leaderboards::Services::BeatmapScoreTimelineService* timelineService,
                         ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
                         ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
                         ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                         ScoreSaber::Features::ScoreSubmission::Services::ScoreUploadPayloadBuilder* payloadBuilder,
                         BeatmapLevel* beatmapLevel,
                         BeatmapKey beatmapKey,
                         ScoreUploadPayload payload,
                         std::optional<Features::LocalPlays::Domain::LocalPlaySaveRequest> localPlayRequest,
                         std::vector<char> replay,
                         bool saveLocalReplay,
                         ScoreSubmissionWorkflow::StatusChanged statusChanged,
                         ScoreSubmissionWorkflow::Completed completed)
        {
            SafePtr<Features::LocalPlays::Services::LocalPlayStore> localPlayStoreSafe(localPlayStore);
            SafePtr<Features::Leaderboards::Services::BeatmapScoreTimelineService> timelineServiceSafe(timelineService);
            SafePtr<ScoreSaber::Utils::MaxScoreCache> maxScoreCacheSafe(maxScoreCache);
            SafePtr<ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService> leaderboardQueryServiceSafe(leaderboardQueryService);
            SafePtr<ScoreSaber::Features::Players::Services::GameSessionService> gameSessionServiceSafe(gameSessionService);
            SafePtr<ScoreSaber::Features::ScoreSubmission::Services::ScoreUploadPayloadBuilder> payloadBuilderSafe(payloadBuilder);
            SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);
            SafeValueType<BeatmapKey> beatmapKeySafe(beatmapKey);

            ScoreSaber::Utils::Async::Run([localPlayStoreSafe, timelineServiceSafe, maxScoreCacheSafe, leaderboardQueryServiceSafe, gameSessionServiceSafe, payloadBuilderSafe, beatmapLevelSafe, beatmapKeySafe, payload, localPlayRequest = std::move(localPlayRequest), replay = std::move(replay), saveLocalReplay, statusChanged, completed]() {
                int maxScore = 0;
                if (maxScoreCacheSafe && beatmapLevelSafe)
                {
                    auto promise = std::make_shared<std::promise<int>>();
                    auto future = promise->get_future();
                    maxScoreCacheSafe->GetMaxScore(beatmapLevelSafe.ptr(), *beatmapKeySafe, [promise](int value) {
                        promise->set_value(value);
                    });
                    maxScore = future.get();
                }

                std::shared_ptr<Features::LocalPlays::Domain::LocalPlayRecord> localRecord;
                if (localPlayRequest.has_value())
                {
                    localRecord = SavePlayLocallyOnWorker(
                        *localPlayRequest,
                        beatmapLevelSafe.ptr(),
                        *beatmapKeySafe,
                        maxScore,
                        localPlayStoreSafe.ptr(),
                        timelineServiceSafe.ptr(),
                        maxScoreCacheSafe.ptr());
                }

                leaderboardQueryServiceSafe->GetLeaderboardData(
                    maxScore,
                    beatmapLevelSafe.ptr(),
                    *beatmapKeySafe,
                    PlatformLeaderboardsModel::ScoresScope::Global,
                    1,
                    gc_aware_function([localPlayStoreSafe, gameSessionServiceSafe, payloadBuilderSafe, maxScore, payload, replay, localRecord, saveLocalReplay, statusChanged, completed](Data::InternalLeaderboard internalLeaderboard) {
                        bool showUploadState = ShouldShowUploadState(internalLeaderboard, payload.multipliedScore, saveLocalReplay);

                        if (payload.multipliedScore > maxScore)
                        {
                            INFO("Score was better than possible, not uploading!");
                            Complete(completed, Error("Failed to upload (score was impossible)"), showUploadState);
                            return;
                        }

                        ScoreUploadPayload uploadPayload = payload;
                        auto lastAuthenticatedAtUtc = gameSessionServiceSafe->LastAuthenticatedAtUtc();
                        if (lastAuthenticatedAtUtc != std::chrono::system_clock::time_point{} && std::chrono::system_clock::now() - lastAuthenticatedAtUtc > StaleGameSessionAge)
                        {
                            if (gameSessionServiceSafe->RefreshGameSession())
                            {
                                INFO("Refreshed stale ScoreSaber game session before upload.");
                                uploadPayload = payloadBuilderSafe->RebuildWithCurrentSession(uploadPayload);
                            }
                            else
                            {
                                WARN("Failed to refresh stale ScoreSaber game session before upload; trying cached session.");
                            }
                        }

                        std::optional<ScoreSaber::Data::GameSession> session = gameSessionServiceSafe->GetGameSession();
                        if (!session.has_value())
                        {
                            ERROR("ScoreSaber is not authenticated, score didn't upload");
                            Complete(completed, Error("ScoreSaber is not authenticated"), showUploadState);
                            return;
                        }

                        if (showUploadState)
                        {
                            Report(statusChanged, ScoreUploadStatus::Uploading, "Uploading score...");
                        }

                        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
                        Core::Api::ScoreSaberApiClient apiClient;
                        ScoreUploadResult uploadResult = UploadWithRetries(apiClient, gameSessionServiceSafe.ptr(), session, payloadBuilderSafe.ptr(), uploadPayload, replay, showUploadState ? statusChanged : nullptr);

                        if (uploadResult.success && localRecord && localPlayStoreSafe)
                        {
                            localPlayStoreSafe->MarkUploaded(localRecord);
                        }

                        Complete(completed, uploadResult, showUploadState);
                    }),
                    false);
            });
        }
    }

    void ScoreSubmissionWorkflow::ctor(ScoreUploadPayloadBuilder* payloadBuilder,
                                       ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
                                       Features::Leaderboards::Services::BeatmapScoreTimelineService* beatmapScoreTimelineService,
                                       ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
                                       Features::LocalPlays::Services::LocalPlayStore* localPlayStore,
                                       ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService)
    {
        INVOKE_CTOR();
        _payloadBuilder = payloadBuilder;
        _maxScoreCache = maxScoreCache;
        _beatmapScoreTimelineService = beatmapScoreTimelineService;
        _leaderboardQueryService = leaderboardQueryService;
        _localPlayStore = localPlayStore;
        _gameSessionService = gameSessionService;
    }

    void ScoreSubmissionWorkflow::SubmitScore(BeatmapLevel* beatmapLevel, BeatmapKey beatmapKey, LevelCompletionResults* levelCompletionResults, float playOutcomeTime, std::optional<ScoreSaber::Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride, bool saveLocalReplay, StatusChanged statusChanged, Completed completed)
    {
        auto replayResult = ScoreSaber::Services::ReplayService::WriteSerializedReplay();
        if (!replayResult.has_value() || replayResult->replay.empty())
        {
            ERROR("Failed to serialize replay, not uploading score");
            Complete(completed, Error("Failed to upload (failed to serialize replay)"), saveLocalReplay);
            return;
        }

        float outcomeTime = GetPlayOutcomeTime(levelCompletionResults, playOutcomeTime, replayResult->failTime);
        auto localRequest = BuildLocalPlayRequest(beatmapLevel, beatmapKey, levelCompletionResults, outcomeTime, playOutcomeOverride, *replayResult, _gameSessionService);
        ScoreUploadPayload payload = _payloadBuilder->Build(beatmapLevel, beatmapKey, levelCompletionResults, outcomeTime, playOutcomeOverride);
        INFO("Upload payload size: data={:d} chars, replay={:d} bytes", payload.encryptedScoreData.size(), replayResult->replay.size());
        UploadScore(_localPlayStore, _beatmapScoreTimelineService, _maxScoreCache, _leaderboardQueryService, _gameSessionService, _payloadBuilder, beatmapLevel, beatmapKey, std::move(payload), std::move(localRequest), std::move(replayResult->replay), saveLocalReplay, statusChanged, completed);
    }

    void ScoreSubmissionWorkflow::SaveLocalPlayOnly(BeatmapLevel* beatmapLevel, BeatmapKey beatmapKey, LevelCompletionResults* levelCompletionResults, float playOutcomeTime, std::optional<ScoreSaber::Core::Gameplay::ScoreSaberPlayOutcome> playOutcomeOverride)
    {
        auto replayResult = ScoreSaber::Services::ReplayService::WriteSerializedReplay();
        if (!replayResult.has_value())
        {
            return;
        }

        float outcomeTime = GetPlayOutcomeTime(levelCompletionResults, playOutcomeTime, replayResult->failTime);
        auto localRequest = BuildLocalPlayRequest(beatmapLevel, beatmapKey, levelCompletionResults, outcomeTime, playOutcomeOverride, *replayResult, _gameSessionService);
        if (!localRequest.has_value())
        {
            return;
        }

        SafePtr<Features::LocalPlays::Services::LocalPlayStore> localPlayStoreSafe(_localPlayStore);
        SafePtr<Features::Leaderboards::Services::BeatmapScoreTimelineService> timelineServiceSafe(_beatmapScoreTimelineService);
        SafePtr<ScoreSaber::Utils::MaxScoreCache> maxScoreCacheSafe(_maxScoreCache);
        SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);
        SafeValueType<BeatmapKey> beatmapKeySafe(beatmapKey);

        ScoreSaber::Utils::Async::Run([localRequest = std::move(*localRequest), beatmapLevelSafe, beatmapKeySafe, localPlayStoreSafe, timelineServiceSafe, maxScoreCacheSafe]() {
            SavePlayLocallyOnWorker(
                localRequest,
                beatmapLevelSafe.ptr(),
                *beatmapKeySafe,
                0,
                localPlayStoreSafe.ptr(),
                timelineServiceSafe.ptr(),
                maxScoreCacheSafe.ptr());
        });
    }

    void ScoreSubmissionWorkflow::DiscardReplay()
    {
        ScoreSaber::Services::ReplayService::DiscardReplay();
    }
}
