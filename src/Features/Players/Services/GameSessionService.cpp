#include "Features/Players/Services/GameSessionService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Presentation/PlayerPresentation.hpp"
#include "Core/Api/UploadTrust/UploadTrustBuildMetadata.hpp"
#include "Features/Players/Domain/GameAuthenticationRequest.hpp"
#include "Features/Players/Domain/GameAuthenticationResult.hpp"
#include "Features/Players/Domain/LocalPlayerInfo.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/Event.hpp"
#include "Utils/SafePtr.hpp"
#include "Utils/StringUtils.hpp"
#include "logging.hpp"
#include "static.hpp"

#include <System/Action.hpp>
#include <System/IO/Directory.hpp>
#include <beatsaber-hook/shared/config/rapidjson-utils.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <custom-types/shared/delegate.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <chrono>
#include <mutex>
#include <thread>
#include <utility>

using namespace StringUtils;
using namespace BSML;

DEFINE_TYPE(ScoreSaber::Features::Players::Services, GameSessionService);

namespace ScoreSaber::Features::Players::Services
{
    using ScoreSaber::Services::PlayerService::LoginStatus;

    namespace
    {
        struct PlayerInfo
        {
            std::string playerKey;
            std::string serverKey;
            std::optional<Core::Api::UploadTrust::UploadTrustSession> uploadTrust;
            LoginStatus loginStatus = LoginStatus::None;
            std::string loginStatusText;
            Data::Player localPlayerData;
            std::optional<Data::LocalPlayerInfo> localPlayerInfo;
            std::chrono::system_clock::time_point lastAuthenticatedAtUtc{};
        };

        PlayerInfo playerInfo;
        std::mutex authLock;
        ScoreSaber::Utils::Event<LoginStatus, const std::string&> loginStatusChanged;

        enum AuthState
        {
            NotStarted,
            Started,
            Finished
        } authState;
        int authGeneration = 0;
        int playerInfoLoopGeneration = 0;
        std::vector<std::function<void(LoginStatus)>> finishedCallbacks;

        std::optional<Data::GameSession> BuildGameSessionLocked()
        {
            if (playerInfo.loginStatus != LoginStatus::Success)
                return std::nullopt;

            Data::GameSession session;
            session.playerId = playerInfo.localPlayerData.id;
            if (playerInfo.localPlayerInfo.has_value() && !playerInfo.localPlayerInfo->playerName.empty())
                session.playerName = playerInfo.localPlayerInfo->playerName;
            else
                session.playerName = playerInfo.localPlayerData.plainName;
            session.sessionId = playerInfo.serverKey;
            session.sessionKey = playerInfo.playerKey;
            session.uploadTrust = playerInfo.uploadTrust;

            if (!session.IsAuthenticated())
                return std::nullopt;

            return session;
        }

        void SetLoginStatusLocked(LoginStatus loginStatus, const std::string& statusText)
        {
            playerInfo.loginStatus = loginStatus;
            playerInfo.loginStatusText = statusText;
        }

        void DispatchLoginStatusChanged(LoginStatus loginStatus, std::string statusText)
        {
            if (loginStatus == LoginStatus::Error || loginStatus == LoginStatus::None || loginStatus == LoginStatus::Unpaired)
            {
                if (auto realms = Features::Realms::RealmSelection::Current())
                {
                    realms->Revoke(true);
                }
            }
            ScoreSaber::Utils::Async::Main([loginStatus, statusText = std::move(statusText)] {
                loginStatusChanged.Invoke(loginStatus, statusText);
            });
        }

        void NotifyAuthenticationFinished(LoginStatus loginStatus, int expectedGeneration = -1)
        {
            std::vector<std::function<void(LoginStatus)>> callbacks;
            {
                std::lock_guard lock(authLock);
                if (expectedGeneration != -1 && expectedGeneration != authGeneration)
                {
                    return;
                }

                authState = Finished;
                callbacks.swap(finishedCallbacks);
            }

            for (auto& callback : callbacks)
            {
                if (!callback)
                    continue;

                ScoreSaber::Utils::Async::Main([callback = std::move(callback), loginStatus] {
                    callback(loginStatus);
                });
            }
        }

        std::optional<Data::LocalPlayerInfo> ReadLocalPlayerInfo()
        {
            Core::Api::UploadTrust::UploadTrustBuildMetadata buildMetadata = Core::Api::UploadTrust::UploadTrustBuildMetadata::FromBuildConfig();
            bool useDevelopmentAuth = buildMetadata.HasDevelopmentAuth();

            Data::LocalPlayerInfo localPlayerInfo;
            localPlayerInfo.authType = useDevelopmentAuth ? 3 : 2;

            if (useDevelopmentAuth)
            {
                localPlayerInfo.nonce = buildMetadata.developmentAuthNonce;
                localPlayerInfo.playerId = buildMetadata.developmentPlayerId;
                localPlayerInfo.playerName = buildMetadata.developmentPlayerName;
            }
            else if (fileexists(ScoreSaber::Static::STEAM_KEY_PATH))
            {
                std::string rawAuthData = readfile(ScoreSaber::Static::STEAM_KEY_PATH);
                std::vector<std::string> splitAuthData = split(rawAuthData, ':');

                if (splitAuthData.size() > 1)
                {
                    localPlayerInfo.nonce = splitAuthData[0];
                    localPlayerInfo.playerId = splitAuthData[1];
                }
            }

            if (localPlayerInfo.playerId.empty() && fileexists(ScoreSaber::Static::STEAM_KEY_PATH))
            {
                std::string rawAuthData = readfile(ScoreSaber::Static::STEAM_KEY_PATH);
                std::vector<std::string> splitAuthData = split(rawAuthData, ':');
                if (splitAuthData.size() > 1)
                    localPlayerInfo.playerId = splitAuthData[1];
            }

            if (localPlayerInfo.nonce.empty() || localPlayerInfo.playerId.empty())
            {
                return std::nullopt;
            }

            if (!useDevelopmentAuth)
            {
                if (fileexists(ScoreSaber::Static::FRIENDS_PATH))
                {
                    localPlayerInfo.friends = readfile(ScoreSaber::Static::FRIENDS_PATH);
                }
                else
                {
                    writefile(ScoreSaber::Static::FRIENDS_PATH, "76561198283584459," + localPlayerInfo.playerId);
                    localPlayerInfo.friends = readfile(ScoreSaber::Static::FRIENDS_PATH);
                }
            }

            return localPlayerInfo;
        }

        Data::GameAuthenticationRequest CreateAuthenticateRequest(const Data::LocalPlayerInfo& localPlayerInfo)
        {
            Data::GameAuthenticationRequest request;
            request.authType = localPlayerInfo.authType;
            request.playerId = localPlayerInfo.playerId;
            request.nonce = localPlayerInfo.nonce;
            request.friendIds = localPlayerInfo.friends;
            request.playerName = localPlayerInfo.playerName;
            return request;
        }

        bool AuthenticateWithScoreSaber(const Data::LocalPlayerInfo& localPlayerInfo, bool updateLocalPlayer, int expectedGeneration = -1, bool awaitRealms = false)
        {
            Core::Api::ScoreSaberApiClient apiClient;
            Data::GameAuthenticationResult authResult = apiClient.AuthenticateGame(CreateAuthenticateRequest(localPlayerInfo));
            if (authResult.status != Data::GameSessionStatus::Success || !authResult.session.has_value() || !authResult.session->IsAuthenticated())
            {
                ERROR("ScoreSaber authentication failed: {:s}", authResult.message.c_str());
                return false;
            }

            Data::GameSession newSession = authResult.session.value();
            bool initialLogin = false;
            {
                std::lock_guard lock(authLock);
                if (expectedGeneration != -1 && expectedGeneration != authGeneration)
                {
                    return false;
                }
                initialLogin = playerInfo.loginStatus != LoginStatus::Success || playerInfo.serverKey.empty() || playerInfo.playerKey.empty();
            }

            auto realms = Features::Realms::RealmSelection::Current();
            if (initialLogin && realms)
            {
                realms->RefreshSync(apiClient, newSession, false);
            }

            {
                std::lock_guard lock(authLock);
                if (expectedGeneration != -1 && expectedGeneration != authGeneration)
                {
                    return false;
                }

                playerInfo.playerKey = newSession.sessionKey;
                playerInfo.serverKey = newSession.sessionId;
                playerInfo.uploadTrust = newSession.uploadTrust;
                playerInfo.lastAuthenticatedAtUtc = std::chrono::system_clock::now();

                if (updateLocalPlayer || playerInfo.localPlayerData.id.empty())
                {
                    playerInfo.localPlayerData = Data::Player(localPlayerInfo.playerId);
                    playerInfo.localPlayerData.name = Paper::StringConvert::from_utf8(localPlayerInfo.playerName);
                }

                if (updateLocalPlayer || !playerInfo.localPlayerInfo.has_value())
                {
                    playerInfo.localPlayerInfo = localPlayerInfo;
                }
            }

            if (!initialLogin && realms)
            {
                if (awaitRealms)
                {
                    realms->RefreshSync(apiClient, newSession, true);
                }
                else
                {
                    realms->RefreshAsync(newSession, true);
                }
            }

            return true;
        }

        void FinishWithStatus(LoginStatus status, std::string statusText, int expectedGeneration = -1)
        {
            {
                std::lock_guard lock(authLock);
                if (expectedGeneration != -1 && expectedGeneration != authGeneration)
                {
                    return;
                }

                SetLoginStatusLocked(status, statusText);
            }
            DispatchLoginStatusChanged(status, std::move(statusText));
            NotifyAuthenticationFinished(status, expectedGeneration);
        }

    }

    void GameSessionService::ctor()
    {
        INVOKE_CTOR();
    }

    void GameSessionService::Initialize()
    {
        EnsureAuthenticated(false, nullptr);
    }

    GameSessionService::LoginStatus GameSessionService::GetStatus() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.loginStatus;
    }

    std::string GameSessionService::GetStatusMessage() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.loginStatusText;
    }

    bool GameSessionService::HasSavedCredential() const
    {
        return ReadLocalPlayerInfo().has_value();
    }

    std::string GameSessionService::GetLocalPlayerId() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.localPlayerData.id;
    }

    StringW GameSessionService::GetLocalPlayerName() const
    {
        std::u16string name;
        {
            std::lock_guard lock(authLock);
            name = playerInfo.localPlayerData.name;
        }
        return StringW(name);
    }

    std::string GameSessionService::GetPlayerKey() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.playerKey;
    }

    std::optional<ScoreSaber::Data::GameSession> GameSessionService::GetGameSession() const
    {
        std::lock_guard lock(authLock);
        return BuildGameSessionLocked();
    }

    std::optional<ScoreSaber::Data::LocalPlayerInfo> GameSessionService::GetLocalPlayerInfo() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.localPlayerInfo;
    }

    bool GameSessionService::HasAuthenticatedSession() const
    {
        return GetGameSession().has_value();
    }

    std::chrono::system_clock::time_point GameSessionService::LastAuthenticatedAtUtc() const
    {
        std::lock_guard lock(authLock);
        return playerInfo.lastAuthenticatedAtUtc;
    }

    uint64_t GameSessionService::AddLoginStatusChangedHandler(std::function<void(LoginStatus, const std::string&)> handler)
    {
        return loginStatusChanged.Add(std::move(handler));
    }

    void GameSessionService::RemoveLoginStatusChangedHandler(uint64_t token)
    {
        loginStatusChanged.Remove(token);
    }

    void GameSessionService::EnsureAuthenticated(bool forceRefresh, LoginCallback finished)
    {
        bool authenticated = false;
        bool started = false;
        int requestGeneration = 0;
        {
            std::lock_guard lock(authLock);
            if (!forceRefresh && playerInfo.loginStatus == LoginStatus::Success && BuildGameSessionLocked().has_value())
            {
                authenticated = true;
            }
            else
            {
                finishedCallbacks.push_back(std::move(finished));
                if (authState == Started)
                    return;

                authState = Started;
                started = true;
                requestGeneration = authGeneration;
                SetLoginStatusLocked(LoginStatus::InProgress, "Signing into ScoreSaber...");
            }
        }

        if (started)
        {
            DispatchLoginStatusChanged(LoginStatus::InProgress, "Signing into ScoreSaber...");
        }

        if (authenticated)
        {
            ScoreSaber::Utils::Async::Main([finished = std::move(finished)] {
                if (finished)
                {
                    finished(LoginStatus::Success);
                }
            });
            return;
        }

        std::optional<Data::LocalPlayerInfo> localPlayerInfo = ReadLocalPlayerInfo();
        if (!localPlayerInfo.has_value())
        {
            INFO("No saved ScoreSaber Quest credential; waiting for device pairing");
            FinishWithStatus(LoginStatus::Unpaired, "Sign in to submit scores and track ranks", requestGeneration);
            return;
        }

        ScoreSaber::Utils::Async::Run([localPlayerInfo, requestGeneration] {
            constexpr int MaxAttempts = 3;
            bool succeeded = false;
            for (int attempt = 1; attempt <= MaxAttempts; ++attempt)
            {
                {
                    std::lock_guard lock(authLock);
                    if (requestGeneration != authGeneration)
                    {
                        return;
                    }
                }

                try
                {
                    if (AuthenticateWithScoreSaber(localPlayerInfo.value(), true, requestGeneration, true))
                    {
                        succeeded = true;
                        break;
                    }
                }
                catch (const std::exception& exception)
                {
                    ERROR("Authentication attempt {}/{} failed: {:s}", attempt, MaxAttempts, exception.what());
                }

                if (attempt < MaxAttempts)
                {
                    std::this_thread::sleep_for(std::chrono::seconds(attempt));
                }
            }

            if (!succeeded)
            {
                FinishWithStatus(LoginStatus::Error, "Could not connect to ScoreSaber", requestGeneration);
                return;
            }

            std::string successText = Core::Presentation::PlayerPresentation::GetLoginSuccessText(localPlayerInfo->playerId);
            {
                std::lock_guard lock(authLock);
                if (requestGeneration != authGeneration)
                {
                    return;
                }

                SetLoginStatusLocked(LoginStatus::Success, successText);
            }
            DispatchLoginStatusChanged(LoginStatus::Success, std::move(successText));
            NotifyAuthenticationFinished(LoginStatus::Success, requestGeneration);
            ScoreSaber::Utils::Async::Main([]() {
                auto* container = BSML::Helpers::GetDiContainer();
                auto* gameSessionService = container ? container->TryResolve<ScoreSaber::Features::Players::Services::GameSessionService*>() : nullptr;
                if (gameSessionService)
                {
                    gameSessionService->UpdatePlayerInfoThread();
                }
            });
        });
    }

    void GameSessionService::RefreshRealms()
    {
        if (GetStatus() == LoginStatus::InProgress)
        {
            return;
        }

        auto realms = Features::Realms::RealmSelection::Current();
        if (!realms)
        {
            return;
        }

        if (!realms->Session().has_value())
        {
            EnsureAuthenticated(true, nullptr);
        }
        else
        {
            realms->RefreshAsync(GetGameSession(), true);
        }
    }

    bool GameSessionService::RefreshGameSession()
    {
        if (GetStatus() != LoginStatus::Success)
            return false;

        std::optional<Data::LocalPlayerInfo> localPlayerInfo = ReadLocalPlayerInfo();
        if (!localPlayerInfo.has_value())
            return false;

        try
        {
            return AuthenticateWithScoreSaber(localPlayerInfo.value(), false, -1, true) && GetGameSession().has_value();
        }
        catch (const std::exception& exception)
        {
            ERROR("Failed to refresh ScoreSaber game session: {:s}", exception.what());
            return false;
        }
    }

    void GameSessionService::GetPlayerInfo(std::string playerId, bool full, std::function<void(std::optional<ScoreSaber::Data::Player>)> finished)
    {
        if (!finished)
            return;

        ScoreSaber::Utils::Async::RunThenMain([playerId = std::move(playerId), full] {
            try
            {
                Core::Api::ScoreSaberApiClient apiClient;
                return std::optional<ScoreSaber::Data::Player>(apiClient.GetPlayerProfile(playerId, full));
            }
            catch (const std::exception& exception)
            {
                ERROR("Failed to load ScoreSaber player: {:s}", exception.what());
                return std::optional<ScoreSaber::Data::Player>(std::nullopt);
            }
        },
        [finished = std::move(finished)](std::optional<ScoreSaber::Data::Player> player) {
            finished(player);
        });
    }

    void GameSessionService::UpdatePlayerInfoThread()
    {
        int loopGen = 0;
        {
            std::lock_guard lock(authLock);
            loopGen = ++playerInfoLoopGeneration;
        }

        UpdatePlayerInfo();

        SafePtr<GameSessionService> self(this);
        ScoreSaber::Utils::Async::After(300.0f, [self, loopGen] {
            bool active = false;
            {
                std::lock_guard lock(authLock);
                active = playerInfoLoopGeneration == loopGen && playerInfo.loginStatus == LoginStatus::Success;
            }
            if (self && active)
            {
                self->UpdatePlayerInfoThread();
            }
        });
    }

    void GameSessionService::UpdatePlayerInfo()
    {
        auto* container = BSML::Helpers::GetDiContainer();
        auto panelSession = container ? container->TryResolve<ScoreSaber::Features::Players::Services::LocalPlayerPanelSession*>() : nullptr;
        if (panelSession)
        {
            panelSession->Refresh([](Data::LocalPlayerPanelState state) {
                if (state.player.has_value())
                {
                    std::lock_guard lock(authLock);
                    playerInfo.localPlayerData = state.player.value();
                    if (playerInfo.localPlayerInfo.has_value() && !state.player->plainName.empty())
                        playerInfo.localPlayerInfo->playerName = state.player->plainName;
                }
            });
            return;
        }

        std::string localId = GetLocalPlayerId();
        if (localId.empty())
        {
            return;
        }

        GetPlayerInfo(localId, true, [](std::optional<Data::Player> playerData) {
            if (playerData.has_value())
            {
                std::lock_guard lock(authLock);
                playerInfo.localPlayerData = playerData.value();
                if (playerInfo.localPlayerInfo.has_value() && !playerData->plainName.empty())
                    playerInfo.localPlayerInfo->playerName = playerData->plainName;
            }
        });
    }

    void GameSessionService::MarkSignedOut()
    {
        std::string statusText = "Sign in to submit scores and track ranks";
        {
            std::lock_guard lock(authLock);
            authGeneration++;
            playerInfoLoopGeneration++;
            playerInfo = PlayerInfo();
            authState = Finished;
            finishedCallbacks.clear();
            SetLoginStatusLocked(LoginStatus::Unpaired, statusText);
        }
        DispatchLoginStatusChanged(LoginStatus::Unpaired, std::move(statusText));
    }

    void GameSessionService::OnSoftRestart()
    {
        std::lock_guard lock(authLock);
        authGeneration++;
        playerInfoLoopGeneration++;
        playerInfo = PlayerInfo();
        authState = NotStarted;
        finishedCallbacks.clear();
    }
}
