#pragma once
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include "Features/Players/Services/PlayerService.hpp"
#include "Features/Players/Domain/GameSession.hpp"
#include "Features/Players/Domain/LocalPlayerInfo.hpp"
#include "Features/Players/Domain/Player.hpp"

#include <System/zzzz__Object_def.hpp>
#include <Zenject/IInitializable.hpp>
#include <chrono>
#include <cstdint>
#include <custom-types/shared/macros.hpp>
#include <functional>
#include <lapiz/shared/macros.hpp>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(ScoreSaber::Features::Players::Services, GameSessionService, System::Object, Zenject::IInitializable*) {
    DECLARE_CTOR(ctor);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Initialize, &::Zenject::IInitializable::Initialize);

  public:
    using LoginStatus = ScoreSaber::Services::PlayerService::LoginStatus;
    using LoginCallback = std::function<void(LoginStatus)>;

    LoginStatus GetStatus() const;
    std::string GetStatusMessage() const;
    bool HasSavedCredential() const;
    std::string GetLocalPlayerId() const;
    StringW GetLocalPlayerName() const;
    std::string GetPlayerKey() const;
    std::optional<ScoreSaber::Data::GameSession> GetGameSession() const;
    std::optional<ScoreSaber::Data::LocalPlayerInfo> GetLocalPlayerInfo() const;
    bool HasAuthenticatedSession() const;
    std::chrono::system_clock::time_point LastAuthenticatedAtUtc() const;
    // PC multicast LoginStatusChanged; handlers invoked on the main thread
    uint64_t AddLoginStatusChangedHandler(std::function<void(LoginStatus, const std::string&)> handler);
    void RemoveLoginStatusChangedHandler(uint64_t token);
    void EnsureAuthenticated(bool forceRefresh, LoginCallback finished);
    void RefreshRealms();
    bool RefreshGameSession();
    void GetPlayerInfo(std::string playerId, bool full, std::function<void(std::optional<ScoreSaber::Data::Player>)> finished);
    void UpdatePlayerInfo();
    void UpdatePlayerInfoThread();
    void MarkSignedOut();
    void OnSoftRestart();
};
