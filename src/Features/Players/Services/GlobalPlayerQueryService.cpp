#include "Features/Players/Services/GlobalPlayerQueryService.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Features/Players/Domain/PlayerListQuery.hpp"
#include "logging.hpp"

DEFINE_TYPE(ScoreSaber::Features::Players::Services, GlobalPlayerQueryService);

namespace ScoreSaber::Features::Players::Services
{
    namespace
    {
        ScoreSaber::Data::PlayerQueryScope QueryScopeFor(ScoreSaber::Data::GlobalPlayerScope scope)
        {
            switch (scope)
            {
                case ScoreSaber::Data::GlobalPlayerScope::AroundPlayer:
                    return ScoreSaber::Data::PlayerQueryScope::AroundPlayer;
                case ScoreSaber::Data::GlobalPlayerScope::Friends:
                    return ScoreSaber::Data::PlayerQueryScope::Friends;
                case ScoreSaber::Data::GlobalPlayerScope::Country:
                    return ScoreSaber::Data::PlayerQueryScope::Country;
                case ScoreSaber::Data::GlobalPlayerScope::Region:
                    return ScoreSaber::Data::PlayerQueryScope::Region;
                default:
                    return ScoreSaber::Data::PlayerQueryScope::Global;
            }
        }

        ScoreSaber::Data::PlayerListQuery BuildQuery(ScoreSaber::Data::GlobalPlayerScope scope, int page)
        {
            ScoreSaber::Data::PlayerListQuery query;
            query.page = page;
            query.limit = scope == ScoreSaber::Data::GlobalPlayerScope::AroundPlayer ? 6 : 5;
            query.scope = QueryScopeFor(scope);
            return query;
        }
    }

    void GlobalPlayerQueryService::ctor(GameSessionService* gameSessionService)
    {
        INVOKE_CTOR();
        _gameSessionService = gameSessionService;
    }

    ScoreSaber::Data::GlobalPlayerPage GlobalPlayerQueryService::GetPlayerPage(ScoreSaber::Data::GlobalPlayerScope scope, int page)
    {
        ScoreSaber::Data::GlobalPlayerPage playerPage;
        playerPage.scope = scope;
        playerPage.page = page;

        try
        {
            ScoreSaber::Core::Api::ScoreSaberApiClient apiClient;
            ScoreSaber::Data::PlayerListQuery query = BuildQuery(scope, page);
            std::optional<ScoreSaber::Data::GameSession> session = _gameSessionService->GetGameSession();
            playerPage.players = apiClient.GetPlayers(query, session.has_value() ? &session.value() : nullptr).items;
        }
        catch (const std::exception& exception)
        {
            ERROR("Failed to load ScoreSaber global players: {:s}", exception.what());
        }

        return playerPage;
    }
}
