#include "Features/Players/Services/GlobalPlayerQueryService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Features/Players/Domain/PlayerListQuery.hpp"

#include <algorithm>

DEFINE_TYPE(ScoreSaber::Features::Players::Services, GlobalPlayerQueryService);

namespace ScoreSaber::Features::Players::Services
{
    void GlobalPlayerQueryService::ctor()
    {
        INVOKE_CTOR();
    }

    Data::GlobalPlayerPage GlobalPlayerQueryService::GetPlayerPage(Data::GlobalPlayerScope scope, int page, const std::string& search)
    {
        Data::PlayerListQuery query;
        query.page = std::max(1, page);
        query.limit = PageSize;
        switch (scope)
        {
            case Data::GlobalPlayerScope::AroundPlayer: query.scope = Data::PlayerQueryScope::AroundPlayer; break;
            case Data::GlobalPlayerScope::Friends: query.scope = Data::PlayerQueryScope::Friends; break;
            case Data::GlobalPlayerScope::Country: query.scope = Data::PlayerQueryScope::Country; break;
            case Data::GlobalPlayerScope::Region: query.scope = Data::PlayerQueryScope::Region; break;
            default: query.scope = Data::PlayerQueryScope::Global; break;
        }
        query.search = search;

        Core::Api::ScoreSaberApiClient apiClient;
        auto result = apiClient.GetPlayers(query);

        Data::GlobalPlayerPage playerPage;
        playerPage.scope = scope;
        playerPage.page = query.page;
        playerPage.totalPages = std::max(1, result.metadata.totalPages);
        playerPage.players = std::move(result.items);
        return playerPage;
    }
}
