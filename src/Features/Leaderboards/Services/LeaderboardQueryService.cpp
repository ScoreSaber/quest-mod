#include "Features/Leaderboards/Services/LeaderboardQueryService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Data/Private/Settings.hpp"
#include "Features/Leaderboards/Domain/LeaderboardQuery.hpp"
#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Leaderboards/Services/LeaderboardService.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapDifficultyMethods.hpp>

#include <algorithm>
#include <cctype>

using namespace GlobalNamespace;

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::Services, LeaderboardQueryService);

namespace ScoreSaber::Features::Leaderboards::Services
{
    namespace
    {
        ScoreSaber::Data::LeaderboardQueryScope QueryScopeFor(PlatformLeaderboardsModel::ScoresScope scope)
        {
            switch (scope)
            {
                case PlatformLeaderboardsModel::ScoresScope::AroundPlayer:
                    return ScoreSaber::Data::LeaderboardQueryScope::AroundPlayer;
                case PlatformLeaderboardsModel::ScoresScope::Friends:
                    return ScoreSaber::Data::LeaderboardQueryScope::Friends;
                default:
                    return ScoreSaber::Data::LeaderboardQueryScope::Global;
            }
        }

        ScoreSaber::Data::LeaderboardQueryScope GetLocationScope()
        {
            std::string mode = ScoreSaber::Data::Private::Settings::locationFilterMode;
            std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char c) { return std::tolower(c); });

            if (mode == "region")
                return ScoreSaber::Data::LeaderboardQueryScope::Region;

            if (mode != "country")
                ERROR("Invalid location filter mode, falling back to country");

            return ScoreSaber::Data::LeaderboardQueryScope::Country;
        }

        ScoreSaber::Data::LeaderboardQuery GetLeaderboardQuery(BeatmapKey beatmapKey, PlatformLeaderboardsModel::ScoresScope scope, int page, bool filterAroundCountry)
        {
            ScoreSaber::Data::LeaderboardQuery query;
            query.songHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetSongHash(beatmapKey);
            query.gameMode = "Solo" + std::string(beatmapKey.beatmapCharacteristic->serializedName);
            query.difficulty = BeatmapDifficultyMethods::DefaultRating(beatmapKey.difficulty);
            query.page = page;
            query.limit = 10;
            query.scope = filterAroundCountry ? GetLocationScope() : QueryScopeFor(scope);
            query.hideNoArrows = ScoreSaber::Data::Private::Settings::hideNAScoresFromLeaderboard;
            return query;
        }

        bool IsLeaderboardNotFoundResponse(const ScoreSaber::Core::Api::Generated::ApiException& exception)
        {
            if (exception.statusCode != 404)
                return false;

            std::string errorText = exception.response + " " + exception.message;
            std::transform(errorText.begin(), errorText.end(), errorText.begin(), [](unsigned char c) { return std::tolower(c); });
            return errorText.find("leaderboard not found") != std::string::npos;
        }

        bool IsAuthenticationResponse(const ScoreSaber::Core::Api::Generated::ApiException& exception)
        {
            if (exception.statusCode == 401 || exception.statusCode == 403)
                return true;

            std::string errorText = exception.response + " " + exception.message;
            std::transform(errorText.begin(), errorText.end(), errorText.begin(), [](unsigned char c) { return std::tolower(c); });
            return errorText.find("unauthorized") != std::string::npos ||
                   errorText.find("forbidden") != std::string::npos ||
                   errorText.find("authentication") != std::string::npos ||
                   errorText.find("session") != std::string::npos;
        }

        std::string GetPlayerId(const std::optional<ScoreSaber::Data::GameSession>& session, ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService)
        {
            if (session.has_value())
            {
                return session->playerId;
            }

            return gameSessionService->GetLocalPlayerId();
        }

        ScoreSaber::Data::LeaderboardSnapshot GetLeaderboardWithSessionRefresh(ScoreSaber::Core::Api::ScoreSaberApiClient& apiClient,
                                                                               ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                                                                               const ScoreSaber::Data::LeaderboardQuery& query,
                                                                               std::optional<ScoreSaber::Data::GameSession>& session)
        {
            try
            {
                return apiClient.GetLeaderboard(query);
            }
            catch (const ScoreSaber::Core::Api::Generated::ApiException& exception)
            {
                if (!session.has_value() || !IsAuthenticationResponse(exception) || !gameSessionService->RefreshGameSession())
                {
                    throw;
                }

                WARN("ScoreSaber game session expired while loading leaderboard; refreshed session and retrying.");
                session = gameSessionService->GetGameSession();
                return apiClient.GetLeaderboard(query);
            }
        }
    }

    void LeaderboardQueryService::ctor(LeaderboardPlayerScoreCache* playerScoreCache,
                                       ScoreSaber::ReplaySystem::ReplayStorageService* replayStorageService,
                                       ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService)
    {
        INVOKE_CTOR();
        _playerScoreCache = playerScoreCache;
        _replayStorageService = replayStorageService;
        _gameSessionService = gameSessionService;
    }

    void LeaderboardQueryService::GetLeaderboardData(int maxMultipliedScore,
                                                     BeatmapLevel* beatmapLevel,
                                                     BeatmapKey beatmapKey,
                                                     PlatformLeaderboardsModel::ScoresScope scope,
                                                     int page,
                                                     std::function<void(ScoreSaber::Data::InternalLeaderboard)> finished,
                                                     bool filterAroundCountry)
    {
        if (!ScoreSaber::Utils::ScoreSaberBeatmapKey::TryGetSongHash(beatmapKey).has_value())
        {
            finished(ScoreSaber::Services::LeaderboardService::GetLeaderboardError(ScoreSaber::Utils::ScoreSaberBeatmapKey::IsWip(beatmapKey) ? "ScoreSaber doesn't support WIP levels" : "ScoreSaber doesn't support this level"));
            return;
        }

        SafePtr<LeaderboardQueryService> self(this);
        SafePtr<BeatmapLevel> beatmapLevelSafe(beatmapLevel);

        ScoreSaber::Utils::Async::Run([self, beatmapLevelSafe, beatmapKey, scope, page, filterAroundCountry, maxMultipliedScore, finished] {
            try
            {
                ScoreSaber::Core::Api::ScoreSaberApiClient apiClient;
                ScoreSaber::Data::LeaderboardQuery query = GetLeaderboardQuery(beatmapKey, scope, page, filterAroundCountry);
                std::optional<ScoreSaber::Data::GameSession> session = self->_gameSessionService->GetGameSession();
                ScoreSaber::Data::LeaderboardSnapshot leaderboard = GetLeaderboardWithSessionRefresh(apiClient, self->_gameSessionService, query, session);
                std::optional<int> realmId = leaderboard.leaderboard.realmId > 0
                    ? std::make_optional(leaderboard.leaderboard.realmId)
                    : std::nullopt;
                self->_playerScoreCache->Remember(query, GetPlayerId(session, self->_gameSessionService), leaderboard.playerScore, realmId);
                finished(ScoreSaber::Services::LeaderboardService::ParseLeaderboardData(std::move(leaderboard), beatmapLevelSafe.ptr(), beatmapKey, scope, page, filterAroundCountry, maxMultipliedScore, self->_replayStorageService));
            }
            catch (const ScoreSaber::Core::Api::Generated::ApiException& exception)
            {
                if (IsLeaderboardNotFoundResponse(exception))
                    finished(ScoreSaber::Services::LeaderboardService::GetLeaderboardError("Play this level to create a ScoreSaber leaderboard", true));
                else if (exception.statusCode == 404)
                    finished(ScoreSaber::Services::LeaderboardService::GetLeaderboardError("No scores on this leaderboard!"));
                else
                    finished(ScoreSaber::Services::LeaderboardService::GetLeaderboardError("Received invalid response from server"));
            }
            catch (const std::exception& exception)
            {
                ERROR("Failed to load ScoreSaber leaderboard: {:s}", exception.what());
                finished(ScoreSaber::Services::LeaderboardService::GetLeaderboardError("Received invalid response from server"));
            }
        });
    }
}
