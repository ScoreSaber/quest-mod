#include "Features/Players/PlayersFeatureInstaller.hpp"

#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/GlobalPlayerQueryService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Features/Players/Services/PlayerPlaysService.hpp"

#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>

DEFINE_TYPE(ScoreSaber::Features::Players, PlayersFeatureInstaller);

namespace ScoreSaber::Features::Players
{
    void PlayersFeatureInstaller::InstallBindings()
    {
        Container->BindInterfacesAndSelfTo<Services::GameSessionService*>()->AsSingle();
        Container->Bind<Services::GlobalPlayerQueryService*>()->AsSingle();
        Container->BindInterfacesAndSelfTo<Services::LocalPlayerPanelSession*>()->AsSingle()->NonLazy();
        Container->Bind<Services::PlayerPlaysService*>()->AsSingle();
    }
}
