#include "Features/ScoreSubmission/Services/ScoreSubmissionWorkflow.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Features/Leaderboards/Domain/InternalLeaderboard.hpp"
#include "Features/Leaderboards/Services/MaxScoreCache.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Services/ReplayService.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "logging.hpp"
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <fmt/format.h>
#include <algorithm>
#include <cctype>
#include <chrono>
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

        bool IsRetryable(const ScoreUploadResult& result)
        {
            long statusCode = result.error.has_value() ? result.error->statusCode : 0;
            return statusCode == 0 || statusCode >= 500 || IsUploadTrustError(result) || IsNonceError(result);
        }

        float GetPlayOutcomeTime(LevelCompletionResults* levelCompletionResults, float playOutcomeTime, float recordedFailTime)
        {
            if (levelCompletionResults->levelEndStateType == LevelCompletionResults::LevelEndStateType::Failed && recordedFailTime > 0.0f)
            {
                return recordedFailTime;
            }

            return playOutcomeTime;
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
                                            const std::string& uploadPacket,
                                            const std::string& uploadVersionHash,
                                            const std::vector<char>& replay,
                                            ScoreSubmissionWorkflow::StatusChanged statusChanged)
        {
            ScoreUploadResult uploadResult = Error("Failed to upload score");
            for (int attempt = 1; attempt <= MaxUploadAttempts; attempt++)
            {
                Report(statusChanged, ScoreUploadStatus::Uploading, "Uploading score...");
                INFO("Uploading score...");
                uploadResult = apiClient.UploadScore(session.value(), uploadPacket, uploadVersionHash, replay);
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
                    if (IsUploadTrustError(uploadResult) && !gameSessionService->RefreshUploadTrust())
                    {
                        return uploadResult;
                    }

                    if (IsUploadTrustError(uploadResult))
                    {
                        session = gameSessionService->GetGameSession();
                        if (!session.has_value())
                        {
                            return uploadResult;
                        }
                    }

                    Report(statusChanged, ScoreUploadStatus::Retrying, fmt::format("Failed, attempting again ({:d} of {:d} tries...)", attempt, MaxUploadAttempts));
                    ERROR("Score failed to upload, retrying");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                }
            }

            return uploadResult;
        }

        void UploadScore(ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                         ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
                         ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
                         ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                         BeatmapLevel* beatmapLevel,
                         BeatmapKey beatmapKey,
                         ScoreUploadPayload payload,
                         std::vector<char> replay,
                         bool saveLocalReplay,
                         ScoreSubmissionWorkflow::StatusChanged statusChanged,
                         ScoreSubmissionWorkflow::Completed completed)
        {
            SafePtr<ScoreSaber::ReplaySystem::ReplayStorageService> replayStorageServiceSafe(replayStorageService);
            SafePtr<ScoreSaber::Utils::MaxScoreCache> maxScoreCacheSafe(maxScoreCache);
            SafePtr<ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService> leaderboardQueryServiceSafe(leaderboardQueryService);
            SafePtr<ScoreSaber::Features::Players::Services::GameSessionService> gameSessionServiceSafe(gameSessionService);
            SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);

            ScoreSaber::Utils::Async::Run([replayStorageServiceSafe, maxScoreCacheSafe, leaderboardQueryServiceSafe, gameSessionServiceSafe, beatmapLevelSafe, beatmapKey, payload, replay = std::move(replay), saveLocalReplay, statusChanged, completed] {
                maxScoreCacheSafe->GetMaxScore(beatmapLevelSafe.ptr(), beatmapKey, gc_aware_function([replayStorageServiceSafe, leaderboardQueryServiceSafe, gameSessionServiceSafe, beatmapLevelSafe, beatmapKey, payload, replay, saveLocalReplay, statusChanged, completed](int maxScore) {
                    leaderboardQueryServiceSafe->GetLeaderboardData(maxScore,
                        beatmapLevelSafe.ptr(), beatmapKey, PlatformLeaderboardsModel::ScoresScope::Global, 1, gc_aware_function([=](Data::InternalLeaderboard internalLeaderboard) {
                        bool showUploadState = ShouldShowUploadState(internalLeaderboard, payload.multipliedScore, saveLocalReplay);

                        if (payload.multipliedScore > maxScore)
                        {
                            INFO("Score was better than possible, not uploading!");
                            Complete(completed, Error("Failed to upload (score was impossible)"), showUploadState);
                            return;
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
                        ScoreUploadResult uploadResult = UploadWithRetries(apiClient, gameSessionServiceSafe.ptr(), session, payload.encryptedScoreData, payload.uploadVersionHash, replay, showUploadState ? statusChanged : nullptr);

                        if (uploadResult.success && showUploadState)
                        {
                            replayStorageServiceSafe->SaveLocalReplay(gameSessionServiceSafe->GetLocalPlayerId(), beatmapKey, replay);
                        }

                        Complete(completed, uploadResult, showUploadState);
                    }),
                    false);
                }));
            });
        }
    }

    void ScoreSubmissionWorkflow::ctor(ScoreUploadPayloadBuilder* payloadBuilder,
                                       ScoreSaber::Utils::MaxScoreCache* maxScoreCache,
                                       ScoreSaber::Features::Leaderboards::Services::LeaderboardQueryService* leaderboardQueryService,
                                       ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                                       ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService)
    {
        INVOKE_CTOR();
        _payloadBuilder = payloadBuilder;
        _maxScoreCache = maxScoreCache;
        _leaderboardQueryService = leaderboardQueryService;
        _replayStorageService = replayStorageService;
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
        ScoreUploadPayload payload = _payloadBuilder->Build(beatmapLevel, beatmapKey, levelCompletionResults, outcomeTime, playOutcomeOverride);
        INFO("Upload payload size: data={:d} chars, replay={:d} bytes", payload.encryptedScoreData.size(), replayResult->replay.size());
        UploadScore(_replayStorageService, _maxScoreCache, _leaderboardQueryService, _gameSessionService, beatmapLevel, beatmapKey, payload, replayResult->replay, saveLocalReplay, statusChanged, completed);
    }

    void ScoreSubmissionWorkflow::DiscardReplay()
    {
        ScoreSaber::Services::ReplayService::DiscardReplay();
    }

    void ScoreSubmissionWorkflow::WriteReplayOnly(BeatmapLevel* beatmapLevel, BeatmapKey beatmapKey, LevelCompletionResults* levelCompletionResults, float playOutcomeTime)
    {
        (void)beatmapLevel;
        (void)beatmapKey;
        (void)levelCompletionResults;
        (void)playOutcomeTime;
        ScoreSaber::Services::ReplayService::DiscardReplay();
    }
}
