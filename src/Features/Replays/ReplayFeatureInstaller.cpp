#include "Features/Replays/ReplayFeatureInstaller.hpp"

#include "Features/Replays/PendingReplayLauncher.hpp"
#include "Features/Replays/RecentReplayCache.hpp"
#include "Features/Replays/ReplayLoader.hpp"
#include "Features/Replays/ReplayStorageService.hpp"
#include "Features/Replays/Services/ReplayQueryService.hpp"
#include "Features/Replays/UI/ResultsViewReplayButtonController.hpp"

#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem, ReplayFeatureInstaller);

namespace ScoreSaber::ReplaySystem
{
    void ReplayFeatureInstaller::InstallBindings()
    {
        auto container = Container;
        container->Bind<RecentReplayCache*>()->AsSingle();
        container->Bind<ReplayStorageService*>()->AsSingle();
        container->Bind<Services::ReplayQueryService*>()->AsSingle();
        container->Bind<ReplayLoader*>()->AsSingle();
        container->Bind<PendingReplayLauncher*>()->AsSingle()->NonLazy();
        container->BindInterfacesTo<UI::ResultsViewReplayButtonController*>()->AsSingle();
    }
}
