#include "Core/Api/ScoreSaberApiClient.hpp"

#include "Core/Api/UploadTrust/UploadTrustHeaderBuilder.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "static.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <future>
#include <paper2_scotland2/shared/string_convert.hpp>
#include <sstream>
#include <utility>

namespace ScoreSaber::Core::Api
{
    using ScoreSaber::Data::GameAuthenticationRequest;
    using ScoreSaber::Data::GameSession;
    using ScoreSaber::Data::LeaderboardQuery;
    using ScoreSaber::Data::LeaderboardQueryScope;
    using ScoreSaber::Data::PlayerListQuery;
    using ScoreSaber::Data::PlayerPlay;
    using ScoreSaber::Data::PlayerPlaysTab;
    using ScoreSaber::Data::PlayerQueryScope;

    namespace
    {
        using namespace ScoreSaber::Core::Api::Generated;

        long ToLong(const std::string& value)
        {
            try
            {
                return std::stol(value);
            }
            catch (...)
            {
                return 0;
            }
        }

        std::string ToLower(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return value;
        }

        std::string Trim(std::string_view value)
        {
            std::size_t start = 0;
            while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start])))
            {
                ++start;
            }
            std::size_t end = value.size();
            while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1])))
            {
                --end;
            }
            return std::string(value.substr(start, end - start));
        }

        std::string JoinModifiers(const std::vector<std::string>& modifiers)
        {
            std::ostringstream result;
            for (size_t i = 0; i < modifiers.size(); ++i)
            {
                if (i > 0)
                    result << ",";
                result << modifiers[i];
            }
            return result.str();
        }

        std::u16string ToPlayerName(const std::string& playerNameInGame, const std::string& name)
        {
            return Paper::StringConvert::from_utf8(playerNameInGame.empty() ? name : playerNameInGame);
        }

        RequestHeaders ToHeaders(const GameSession* session)
        {
            RequestHeaders headers;
            if (!session || !session->IsAuthenticated())
                return headers;

            headers.sessionId = session->sessionId;
            headers.sessionKey = session->sessionKey;
            return headers;
        }

        bool SameSession(const std::optional<GameSession>& a, const std::optional<GameSession>& b)
        {
            if (a.has_value() != b.has_value())
                return false;
            if (!a.has_value())
                return true;
            return a->playerId == b->playerId && a->sessionId == b->sessionId && a->sessionKey == b->sessionKey;
        }

        template <typename Fn>
        auto ReadRealm(Fn&& read, bool includeViewer = false)
        {
            auto realms = Features::Realms::RealmSelection::Current();
            if (!realms)
            {
                return read(std::nullopt, nullptr);
            }

            while (true)
            {
                auto snap = realms->GetSnapshot();
                const GameSession* session = (includeViewer || snap.requiresSession) && snap.session.has_value()
                    ? &snap.session.value()
                    : nullptr;
                try
                {
                    auto result = read(snap.id, session);
                    auto after = realms->GetSnapshot();
                    if (after.revision == snap.revision && SameSession(after.session, snap.session))
                    {
                        return result;
                    }
                }
                catch (const ApiException& ex)
                {
                    auto after = realms->GetSnapshot();
                    if (after.revision != snap.revision || !SameSession(after.session, snap.session))
                    {
                        continue;
                    }

                    bool expired = session != nullptr && ex.statusCode == 401;
                    bool missing = ex.statusCode == 404 && ToLower(ex.response).find("realm not found") != std::string::npos;
                    bool unavailable = snap.isPPv3 && (ex.statusCode == 401 || ex.statusCode == 403 || missing);
                    if (!expired && !unavailable)
                    {
                        throw;
                    }
                    realms->Revoke(expired);
                }
            }
        }

        std::optional<Pivot> GetLeaderboardPivot(LeaderboardQueryScope scope)
        {
            switch (scope)
            {
                case LeaderboardQueryScope::AroundPlayer:
                    return Pivot::Player;
                case LeaderboardQueryScope::Friends:
                    return Pivot::Friends;
                default:
                    return std::nullopt;
            }
        }

        std::optional<std::string> GetLeaderboardScope(const LeaderboardQuery& query)
        {
            switch (query.scope)
            {
                case LeaderboardQueryScope::Country:
                    return "country";
                case LeaderboardQueryScope::Region:
                    return "region";
                case LeaderboardQueryScope::Countries:
                    return query.countries;
                default:
                    return std::nullopt;
            }
        }

        std::optional<Pivot> GetPlayerPivot(PlayerQueryScope scope)
        {
            switch (scope)
            {
                case PlayerQueryScope::AroundPlayer:
                    return Pivot::Player;
                case PlayerQueryScope::Friends:
                    return Pivot::Friends;
                default:
                    return std::nullopt;
            }
        }

        std::optional<PlayerScope> GetPlayerScope(PlayerQueryScope scope)
        {
            switch (scope)
            {
                case PlayerQueryScope::Country:
                    return PlayerScope::Country;
                case PlayerQueryScope::Region:
                    return PlayerScope::Region;
                default:
                    return std::nullopt;
            }
        }

        bool IsNoPlayerScoreResponse(const LeaderboardQuery& query, const ApiException& exception)
        {
            if (query.scope != LeaderboardQueryScope::AroundPlayer || exception.statusCode != 404)
                return false;

            std::string errorText = ToLower(exception.response + " " + exception.message);
            return errorText.find("hasn't set a score") != std::string::npos;
        }

        template <typename TSourcePlayer>
        Data::LeaderboardPlayer ToLeaderboardPlayer(const TSourcePlayer& source)
        {
            Data::LeaderboardPlayer player;
            player.id = source.Id;
            player.name = ToPlayerName(source.PlayerNameInGame, source.Name);
            player.profilePicture = source.Avatar;
            player.country = source.Country;
            player.permissions = static_cast<int>(source.Permissions);
            player.role = source.Role;
            return player;
        }

        template <typename TSourceScore>
        Data::Score ToScore(const TSourceScore& source)
        {
            Data::Score score;
            score.id = static_cast<int>(source.Id);
            score.leaderboardPlayerInfo = ToLeaderboardPlayer(source.Player);
            score.rank = static_cast<int>(source.Rank);
            score.baseScore = static_cast<int>(source.UnmodifiedScore);
            score.modifiedScore = static_cast<int>(source.ModifiedScore);
            score.pp = source.PP;
            score.weight = source.Weight;
            score.modifiers = JoinModifiers(source.Mods);
            score.multiplier = source.UnmodifiedScore == 0.0 ? 0.0 : source.ModifiedScore / source.UnmodifiedScore;
            score.badCuts = static_cast<int>(source.BadCuts);
            score.missedNotes = static_cast<int>(source.MissedNotes);
            score.maxCombo = static_cast<int>(source.MaxCombo);
            score.fullCombo = source.FullCombo;
            score.hmd = source.LegacyHMDId.has_value() ? static_cast<int>(source.LegacyHMDId.value()) : 0;
            if (source.Device.has_value())
            {
                score.deviceHmd = source.Device->HMD;
                score.deviceControllerLeft = source.Device->ControllerLeft;
                score.deviceControllerRight = source.Device->ControllerRight;
            }
            score.personalBest = source.PersonalBest;
            score.playOutcome = source.PlayOutcome;
            score.playOutcomeTime = source.PlayOutcomeTime;
            score.hasReplay = source.HasReplay;
            score.timeSet = source.CreatedAt;
            return score;
        }

        template <typename TMetadata>
        Paging::PageMetadata ToPageMetadata(const TMetadata& source)
        {
            Paging::PageMetadata metadata;
            metadata.page = static_cast<int>(source.Page);
            metadata.itemsPerPage = static_cast<int>(source.ItemsPerPage);
            metadata.totalItems = static_cast<int>(source.TotalItems);
            metadata.totalPages = static_cast<int>(source.TotalPages);
            return metadata;
        }

        bool IsSuccessfulUploadCreatedResponse(const ApiException& exception)
        {
            if (exception.statusCode != 201)
                return false;

            try
            {
                return GameUploadResponse::FromJson(exception.response).Success;
            }
            catch (...)
            {
                return false;
            }
        }

        Data::LeaderboardStatus ToLeaderboardStatus(const std::string& status)
        {
            std::string lower = ToLower(status);
            if (lower == "ranked")
                return Data::LeaderboardStatus::Ranked;
            if (lower == "qualified")
                return Data::LeaderboardStatus::Qualified;
            if (lower == "loved")
                return Data::LeaderboardStatus::Loved;
            return Data::LeaderboardStatus::Unranked;
        }

        template <typename TLeaderboard>
        Data::LeaderboardDetails ToLeaderboardDetails(const TLeaderboard& source)
        {
            Data::LeaderboardDetails details;
            details.id = static_cast<int>(source.Id);
            details.songHash = source.Map.Hash;
            details.songName = source.Map.SongName;
            details.songSubName = source.Map.SongSubName;
            details.songAuthorName = source.Map.SongAuthorName;
            details.levelAuthorName = source.Map.LevelAuthorName;
            details.coverImage = source.Map.CoverUrl;
            details.difficulty = static_cast<int>(source.Difficulty.Difficulty);
            details.difficultyRaw = source.Difficulty.RawDifficulty;
            details.gameMode = source.Difficulty.GameMode;
            details.maxScore = static_cast<int>(source.MaxScore);
            details.plays = static_cast<int>(source.TotalScores);
            details.dailyPlays = static_cast<int>(source.DailyScores);
            details.createdAt = source.CreatedAt;
            details.rankedAt = source.Realm.RankedAt;
            details.qualifiedAt = source.Realm.QualifiedAt;
            details.lovedAt = source.Realm.LovedAt;
            details.status = ToLeaderboardStatus(source.Realm.LeaderboardStatus);
            details.positiveModifiers = source.Realm.PositiveModifiers;
            details.stars = source.Realm.Stars;
            details.realmId = static_cast<int>(source.Realm.RealmId);
            details.realmName = source.Realm.RealmName;
            return details;
        }

        template <typename TStats>
        Data::ScoreStats ToScoreStats(const TStats& source)
        {
            Data::ScoreStats stats;
            stats.totalScore = ToLong(source.TotalScore);
            stats.totalRankedScore = ToLong(source.TotalRankedScore);
            stats.averageRankedAccuracy = source.AverageAccuracy;
            stats.weightedAverageAccuracy = source.WeightedAverageAccuracy;
            stats.completionAccuracy = source.CompletionAccuracy;
            stats.totalPlayCount = static_cast<int>(source.TotalSubmittedPlays);
            stats.totalPlayedLeaderboards = static_cast<int>(source.TotalPlayedLeaderboards);
            stats.rankedPlayCount = static_cast<int>(source.TotalPlayedRankedLeaderboards);
            stats.replaysWatched = static_cast<int>(source.TotalReplayViews);
            stats.rankChange = source.RankChange.has_value() ? static_cast<int>(std::lround(source.RankChange.value())) : 0;
            if (source.Device.has_value())
            {
                stats.deviceHmd = source.Device->HMD.value_or("");
                stats.deviceControllerLeft = source.Device->ControllerLeft.value_or("");
                stats.deviceControllerRight = source.Device->ControllerRight.value_or("");
            }
            return stats;
        }

        template <typename TSource>
        Data::Player ToBasePlayer(const TSource& source)
        {
            Data::Player player;
            player.id = source.Id;
            player.name = ToPlayerName(source.PlayerNameInGame, source.Name);
            player.plainName = source.Name;
            player.profilePicture = source.Avatar;
            player.country = source.Country;
            player.pp = source.Stats.TotalPP;
            player.rank = static_cast<int>(source.Stats.Rank);
            player.countryRank = static_cast<int>(source.Stats.CountryRank);
            player.role = source.Role.value_or("");
            player.scoreStats = ToScoreStats(source.Stats);
            player.permissions = static_cast<int>(source.Permissions);
            player.banned = source.Banned;
            player.inactive = source.Inactive;
            return player;
        }

        Data::Player ToPlayer(const PlayerProfileResponse& source)
        {
            Data::Player player = ToBasePlayer(source);
            player.bio = source.Bio.value_or("");
            player.createdAt = source.CreatedAt;
            player.lastSeenAt = source.LastSeenAt;
            player.followers = static_cast<int>(source.Followers);
            player.following = static_cast<int>(source.Following);

            for (const auto& badge : source.Badges)
            {
                Data::Badge dataBadge;
                dataBadge.description = badge.Description;
                dataBadge.image = badge.Image;
                player.badges.push_back(std::move(dataBadge));
            }

            return player;
        }
    }

    ScoreSaberApiClient::ScoreSaberApiClient()
        : _generated(ScoreSaber::Static::BASE_URL), _uploadTrustClient()
    {
    }

    Data::GameAuthenticationResult ScoreSaberApiClient::AuthenticateGame(const Data::GameAuthenticationRequest& request)
    {
        try
        {
            GameAuthenticateRequest generatedRequest;
            generatedRequest.At = request.authType;
            generatedRequest.PlayerId = request.playerId;
            generatedRequest.Nonce = request.nonce;
            generatedRequest.Friends = request.friendIds;
            generatedRequest.Name = request.playerName;
            _uploadTrustClient.ApplyAuthMetadata(generatedRequest);

            GameAuthenticateResponse response = _generated.AuthenticateGame(generatedRequest);
            if (response.SessionId.empty() || response.Key.empty())
            {
                return Data::GameAuthenticationResult::Failure("Failed to authenticate with ScoreSaber", ScoreSaberApiError::FromMessage("Missing game session"));
            }

            Data::GameSession session;
            session.playerId = request.playerId;
            session.playerName = request.playerName;
            session.sessionId = response.SessionId;
            session.sessionKey = response.Key;
            session.uploadTrust = CreateUploadTrustSession(response);
            return Data::GameAuthenticationResult::Success(std::move(session));
        }
        catch (const ApiException& exception)
        {
            ScoreSaberApiError error;
            error.statusCode = exception.statusCode;
            error.message = exception.message;
            error.rawBody = exception.response;
            return Data::GameAuthenticationResult::Failure(exception.message, error);
        }
        catch (const std::exception& exception)
        {
            return Data::GameAuthenticationResult::Failure(exception.what(), ScoreSaberApiError::FromMessage(exception.what()));
        }
    }

    std::optional<UploadTrust::UploadTrustSession> ScoreSaberApiClient::CreateUploadTrustSession(const GameAuthenticateResponse& response) const
    {
        return _uploadTrustClient.CreateSession(response);
    }

    Data::Private::ScoreUploadResult ScoreSaberApiClient::UploadScore(const Data::GameSession& session, const std::string& uploadData, const std::string& uploadVersionHash, const std::vector<char>& replay)
    {
        if (!session.IsAuthenticated())
            return Data::Private::ScoreUploadResult::Failure("ScoreSaber is not authenticated", ScoreSaberApiError::FromMessage("Missing game session"));
        if (!session.UsesUploadProtocolV2())
            return Data::Private::ScoreUploadResult::Failure("ScoreSaber upload trust is unavailable", ScoreSaberApiError::FromMessage("Current game session does not include v2 upload trust"));
        if (replay.empty())
            return Data::Private::ScoreUploadResult::Failure("Failed to serialize replay", ScoreSaberApiError::FromMessage("Replay payload was empty"));

        UploadTrust::UploadTrustHeaders headers;
        try
        {
            headers = UploadTrust::UploadTrustHeaderBuilder::BuildUploadHeaders(session.sessionId,
                                                                                session.playerId,
                                                                                uploadVersionHash,
                                                                                uploadData,
                                                                                replay,
                                                                                session.uploadTrust.value());
        }
        catch (const std::exception& exception)
        {
            return Data::Private::ScoreUploadResult::Failure(exception.what(), ScoreSaberApiError::FromMessage(exception.what()));
        }

        try
        {
            GameUploadResponse response = _generated.UploadScore(session.sessionKey,
                                                                 session.sessionId,
                                                                 uploadData,
                                                                 replay,
                                                                 headers.uploadVersionHash,
                                                                 headers.uploadSignature,
                                                                 headers.replaySha256,
                                                                 headers.uploadNonce,
                                                                 headers.uploadTimestamp,
                                                                 headers.clientBuildId,
                                                                 headers.uploadProtocol);

            return response.Success
                ? Data::Private::ScoreUploadResult::Success()
                : Data::Private::ScoreUploadResult::Failure("Failed to upload score");
        }
        catch (const ApiException& exception)
        {
            if (IsSuccessfulUploadCreatedResponse(exception))
                return Data::Private::ScoreUploadResult::Success();

            ScoreSaberApiError error;
            error.statusCode = exception.statusCode;
            error.message = exception.message;
            error.rawBody = exception.response;
            return Data::Private::ScoreUploadResult::Failure(exception.message, error);
        }
        catch (const std::exception& exception)
        {
            return Data::Private::ScoreUploadResult::Failure(exception.what(), ScoreSaberApiError::FromMessage(exception.what()));
        }
    }

    Data::LeaderboardSnapshot ScoreSaberApiClient::GetLeaderboard(const Data::LeaderboardQuery& query)
    {
        return ReadRealm([this, query](std::optional<int> realmId, const GameSession* session) {
            RequestHeaders headers = ToHeaders(session);
            bool authenticated = session && session->IsAuthenticated();
            auto detailsFuture = std::async(std::launch::async, [this, query, realmId, headers] {
                return _generated.GetLeaderboard(query.songHash, query.gameMode, query.difficulty, realmId, headers);
            });
            auto scoresFuture = std::async(std::launch::async, [this, query, realmId, authenticated, headers] {
                return _generated.GetLeaderboardScores(query.songHash,
                                                       query.gameMode,
                                                       query.difficulty,
                                                       query.page,
                                                       query.limit,
                                                       GetLeaderboardPivot(query.scope),
                                                       GetLeaderboardScope(query),
                                                       query.hideNoArrows ? std::make_optional(std::string("true")) : std::nullopt,
                                                       realmId,
                                                       authenticated ? std::make_optional(std::string("true")) : std::nullopt,
                                                       headers);
            });

            LeaderboardScoresResponse scoresResponse;
            bool hasScores = true;
            try
            {
                scoresResponse = scoresFuture.get();
            }
            catch (const ApiException& exception)
            {
                if (!IsNoPlayerScoreResponse(query, exception))
                    throw;

                hasScores = false;
            }

            Data::LeaderboardSnapshot leaderboard;
            leaderboard.leaderboard = ToLeaderboardDetails(detailsFuture.get());

            if (!hasScores)
                return leaderboard;

            for (const auto& score : scoresResponse.Data)
                leaderboard.scores.items.push_back(ToScore(score));
            leaderboard.scores.metadata = ToPageMetadata(scoresResponse.Metadata);

            if (scoresResponse.PlayerScore.has_value() && (scoresResponse.PlayerScore->Id > 0.0 || scoresResponse.PlayerScore->Rank > 0.0))
                leaderboard.playerScore = ToScore(*scoresResponse.PlayerScore);

            return leaderboard;
        }, true);
    }

    Data::LeaderboardDetails ScoreSaberApiClient::GetLeaderboardDetails(const Data::LeaderboardQuery& query)
    {
        return ReadRealm([this, query](std::optional<int> realmId, const GameSession* session) {
            return ToLeaderboardDetails(_generated.GetLeaderboard(query.songHash, query.gameMode, query.difficulty, realmId, ToHeaders(session)));
        });
    }

    Paging::PagedResult<Data::Player> ScoreSaberApiClient::GetPlayers(const Data::PlayerListQuery& query)
    {
        std::string trimmedSearch = Trim(query.search);
        return ReadRealm([this, query, trimmedSearch](std::optional<int> realmId, const GameSession* session) {
            auto response = _generated.GetPlayers(query.page,
                                                  query.limit,
                                                  query.scope == PlayerQueryScope::Countries ? std::make_optional(query.countries) : std::nullopt,
                                                  GetPlayerScope(query.scope),
                                                  realmId,
                                                  GetPlayerPivot(query.scope),
                                                  trimmedSearch.empty() ? std::nullopt : std::make_optional(trimmedSearch),
                                                  ToHeaders(session));

            Paging::PagedResult<Data::Player> players;
            for (const auto& player : response.Data)
                players.items.push_back(ToBasePlayer(player));
            players.metadata = ToPageMetadata(response.Metadata);
            return players;
        }, true);
    }

    Data::Player ScoreSaberApiClient::GetPlayerProfile(const std::string& playerId, bool full)
    {
        return ReadRealm([this, playerId, full](std::optional<int> realmId, const GameSession* session) {
            if (full)
                return ToPlayer(_generated.GetPlayer(playerId, realmId, ToHeaders(session)));

            return ToBasePlayer(_generated.GetPlayerBasic(playerId, realmId, ToHeaders(session)));
        });
    }

    Paging::PagedResult<PlayerPlay> ScoreSaberApiClient::GetPlayerPlays(const std::string& playerId, PlayerPlaysTab tab, int page, int limit, const std::string& search)
    {
        std::string trimmedSearch = Trim(search);
        std::string sort = tab == PlayerPlaysTab::Top ? "top" : "recent";
        std::string personalBest = tab == PlayerPlaysTab::All ? "all" : "true";
        return ReadRealm([this, playerId, page, limit, sort, trimmedSearch, personalBest](std::optional<int> realmId, const GameSession* session) {
            auto response = _generated.GetPlayerScores(playerId,
                                                       page,
                                                       limit,
                                                       sort,
                                                       trimmedSearch.empty() ? std::nullopt : std::make_optional(trimmedSearch),
                                                       personalBest,
                                                       realmId,
                                                       std::nullopt,
                                                       ToHeaders(session));

            Paging::PagedResult<PlayerPlay> result;
            for (const auto& item : response.Data)
            {
                PlayerPlay play;
                play.score = ToScore(item.Score);
                play.leaderboard = ToLeaderboardDetails(item.Leaderboard);
                play.displayAccuracy = play.leaderboard.maxScore > 0
                    ? static_cast<double>(play.score.baseScore) / static_cast<double>(play.leaderboard.maxScore)
                    : 0.0;
                result.items.push_back(std::move(play));
            }
            result.metadata = ToPageMetadata(response.Metadata);
            return result;
        });
    }

    Paging::PagedResult<PlayerPlay> ScoreSaberApiClient::GetPlayerLeaderboardPlays(const std::string& playerId, int leaderboardId, int page, int limit)
    {
        return ReadRealm([this, playerId, page, limit, leaderboardId](std::optional<int> realmId, const GameSession* session) {
            auto response = _generated.GetPlayerScores(playerId,
                                                       page,
                                                       limit,
                                                       std::string("recent"),
                                                       std::nullopt,
                                                       std::string("all"),
                                                       realmId,
                                                       leaderboardId,
                                                       ToHeaders(session));

            Paging::PagedResult<PlayerPlay> result;
            for (const auto& item : response.Data)
            {
                PlayerPlay play;
                play.score = ToScore(item.Score);
                play.leaderboard = ToLeaderboardDetails(item.Leaderboard);
                play.displayAccuracy = play.leaderboard.maxScore > 0
                    ? static_cast<double>(play.score.baseScore) / static_cast<double>(play.leaderboard.maxScore)
                    : 0.0;
                result.items.push_back(std::move(play));
            }
            result.metadata = ToPageMetadata(response.Metadata);
            return result;
        });
    }

    std::vector<Generated::RealmSummary> ScoreSaberApiClient::GetRealms(const Data::GameSession* session)
    {
        return _generated.GetRealms(ToHeaders(session));
    }

    Generated::ScoreStatsResponse ScoreSaberApiClient::GetScoreStats(int scoreId)
    {
        return _generated.GetScoreStats(scoreId);
    }

    Generated::MapDetailsResponse ScoreSaberApiClient::GetMapById(int mapId)
    {
        return ReadRealm([this, mapId](std::optional<int> realmId, const GameSession* session) {
            return _generated.GetMapById(mapId, realmId, ToHeaders(session));
        });
    }

    Generated::MapDetailsResponse ScoreSaberApiClient::GetMapByHash(const std::string& hash)
    {
        return ReadRealm([this, hash](std::optional<int> realmId, const GameSession* session) {
            return _generated.GetMapByHash(hash, realmId, ToHeaders(session));
        });
    }

    std::vector<Generated::LivePlayerTournamentSummary> ScoreSaberApiClient::ListLivePlayerTournaments(const Data::GameSession& session)
    {
        return _generated.ListLivePlayerTournaments(ToHeaders(&session));
    }

    std::vector<Generated::LivePlayerRoomSummary> ScoreSaberApiClient::ListLivePlayerRooms(const std::string& tournamentId, const Data::GameSession& session)
    {
        return _generated.ListLivePlayerRooms(tournamentId, ToHeaders(&session));
    }

    Generated::LivePlayerRoomDetails ScoreSaberApiClient::GetLivePlayerRoom(const std::string& tournamentId, const std::string& matchId, const Data::GameSession& session)
    {
        return _generated.GetLivePlayerRoom(tournamentId, matchId, ToHeaders(&session));
    }

    Generated::LivePlayerRoomDetails ScoreSaberApiClient::GetLivePlayerRoomByInviteCode(const std::string& inviteCode, const Data::GameSession& session)
    {
        return _generated.GetLivePlayerRoomByInviteCode(inviteCode, ToHeaders(&session));
    }

    std::vector<char> ScoreSaberApiClient::DownloadReplay(int scoreId)
    {
        return _generated.DownloadReplay(scoreId);
    }
}
