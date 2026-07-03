#include "Features/Players/Services/PlayerService.hpp"

#include "Features/Players/Services/GameSessionService.hpp"

#include <bsml/shared/Helpers/getters.hpp>
#include <utility>

namespace ScoreSaber::Services::PlayerService
{
    namespace
    {
        ScoreSaber::Features::Players::Services::GameSessionService* GetGameSessionService()
        {
            return BSML::Helpers::GetDiContainer()->TryResolve<ScoreSaber::Features::Players::Services::GameSessionService*>();
        }
    }

    void AuthenticateUser(std::function<void(LoginStatus)> finished)
    {
        auto gameSessionService = GetGameSessionService();
        if (gameSessionService != nullptr)
        {
            gameSessionService->EnsureAuthenticated(false, std::move(finished));
        }
        else if (finished)
        {
            finished(LoginStatus::Error);
        }
    }

    void UpdatePlayerInfo()
    {
        auto gameSessionService = GetGameSessionService();
        if (gameSessionService != nullptr)
        {
            gameSessionService->UpdatePlayerInfo();
        }
    }

    void OnSoftRestart()
    {
        auto gameSessionService = GetGameSessionService();
        if (gameSessionService != nullptr)
        {
            gameSessionService->OnSoftRestart();
        }
    }

    std::string GetLocalPlayerId()
    {
        auto gameSessionService = GetGameSessionService();
        return gameSessionService != nullptr ? gameSessionService->GetLocalPlayerId() : "";
    }

    StringW GetLocalPlayerName()
    {
        auto gameSessionService = GetGameSessionService();
        return gameSessionService != nullptr ? gameSessionService->GetLocalPlayerName() : "";
    }

} // namespace ScoreSaber::Services::PlayerService
