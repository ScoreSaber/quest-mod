#include "Features/Players/Services/PlayerProfileService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <utility>

DEFINE_TYPE(ScoreSaber::Features::Players::Services, PlayerProfileService);

namespace ScoreSaber::Features::Players::Services
{
    void PlayerProfileService::ctor()
    {
        INVOKE_CTOR();
    }

    std::optional<ScoreSaber::Data::Player> PlayerProfileService::GetPlayerInfo(const std::string& playerId, bool full)
    {
        if (playerId.empty())
        {
            return std::nullopt;
        }

        try
        {
            Core::Api::ScoreSaberApiClient apiClient;
            return apiClient.GetPlayerProfile(playerId, full);
        }
        catch (const std::exception& exception)
        {
            ERROR("Failed to load ScoreSaber player profile: {:s}", exception.what());
            return std::nullopt;
        }
    }

    void PlayerProfileService::GetPlayerInfoAsync(std::string playerId, bool full, std::function<void(std::optional<ScoreSaber::Data::Player>)> finished)
    {
        if (!finished)
            return;

        SafePtr<PlayerProfileService> self(this);
        ScoreSaber::Utils::Async::RunThenMain(
            [self, playerId = std::move(playerId), full] {
                return self->GetPlayerInfo(playerId, full);
            },
            [finished = std::move(finished)](std::optional<ScoreSaber::Data::Player> player) {
                finished(player);
            });
    }
}
