#pragma once

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Api/Paging/PagedResult.hpp"
#include "Core/Api/UploadTrust/UploadTrustClient.hpp"
#include "Features/Leaderboards/Domain/LeaderboardQuery.hpp"
#include "Features/Leaderboards/Domain/LeaderboardSnapshot.hpp"
#include "Features/Players/Domain/GameAuthenticationRequest.hpp"
#include "Features/Players/Domain/GameAuthenticationResult.hpp"
#include "Features/Players/Domain/GameSession.hpp"
#include "Features/Players/Domain/Player.hpp"
#include "Features/Players/Domain/PlayerListQuery.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"
#include "Features/ScoreSubmission/Domain/ScoreUploadResult.hpp"

#include <optional>
#include <string>
#include <vector>

namespace ScoreSaber::Core::Api
{
    class ScoreSaberApiClient
    {
      public:
        ScoreSaberApiClient();

        Data::GameAuthenticationResult AuthenticateGame(const Data::GameAuthenticationRequest& request);
        Data::Private::ScoreUploadResult UploadScore(const Data::GameSession& session, const std::string& uploadData, const std::string& uploadVersionHash, const std::vector<char>& replay);
        Data::LeaderboardSnapshot GetLeaderboard(const Data::LeaderboardQuery& query);
        Data::LeaderboardDetails GetLeaderboardDetails(const Data::LeaderboardQuery& query);
        Paging::PagedResult<Data::Player> GetPlayers(const Data::PlayerListQuery& query);
        Data::Player GetPlayerProfile(const std::string& playerId, bool full = true);
        Paging::PagedResult<Data::PlayerPlay> GetPlayerPlays(const std::string& playerId, Data::PlayerPlaysTab tab, int page, int limit, const std::string& search = "");
        Paging::PagedResult<Data::PlayerPlay> GetPlayerLeaderboardPlays(const std::string& playerId, int leaderboardId, int page, int limit);
        std::vector<Generated::RealmSummary> GetRealms(const Data::GameSession* session = nullptr);
        Generated::ScoreStatsResponse GetScoreStats(int scoreId);
        Generated::MapDetailsResponse GetMapById(int mapId);
        Generated::MapDetailsResponse GetMapByHash(const std::string& hash);
        std::vector<Generated::LivePlayerTournamentSummary> ListLivePlayerTournaments(const Data::GameSession& session);
        std::vector<Generated::LivePlayerRoomSummary> ListLivePlayerRooms(const std::string& tournamentId, const Data::GameSession& session);
        Generated::LivePlayerRoomDetails GetLivePlayerRoom(const std::string& tournamentId, const std::string& matchId, const Data::GameSession& session);
        Generated::LivePlayerRoomDetails GetLivePlayerRoomByInviteCode(const std::string& inviteCode, const Data::GameSession& session);
        std::vector<char> DownloadReplay(int scoreId);

      private:
        Generated::ScoreSaberApiGeneratedClient _generated;
        UploadTrust::UploadTrustClient _uploadTrustClient;

        std::optional<UploadTrust::UploadTrustSession> CreateUploadTrustSession(const Generated::GameAuthenticateResponse& response) const;
    };
}
