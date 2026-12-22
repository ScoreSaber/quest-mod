#include "Features/Players/Services/PlayerService.hpp"

#include "Features/Players/Services/GameSessionService.hpp"

#include <bsml/shared/Helpers/getters.hpp>

namespace ScoreSaber::Services::PlayerService
{
    namespace
    {
        ScoreSaber::Features::Players::Services::GameSessionService* GetGameSessionService()
        {
            return BSML::Helpers::GetDiContainer()->TryResolve<ScoreSaber::Features::Players::Services::GameSessionService*>();
        }
    }

    void OnSoftRestart()
    {
        auto gameSessionService = GetGameSessionService();
        if (gameSessionService)
        {
            gameSessionService->OnSoftRestart();
        }
    }

    StringW GetLocalPlayerName()
    {
        auto gameSessionService = GetGameSessionService();
        return gameSessionService ? gameSessionService->GetLocalPlayerName() : "";
    }

} // namespace ScoreSaber::Services::PlayerService
