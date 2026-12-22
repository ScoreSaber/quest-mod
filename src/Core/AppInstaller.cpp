#include "Core/AppInstaller.hpp"

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/ScoreSaberRuntimeInfo.hpp"
#include "Core/Timing/ScoreSaberClock.hpp"
#include "Features/Live/Compete/Services/CompeteGameplayControl.hpp"
#include "Features/Live/Compete/Services/CompeteGameplayState.hpp"
#include "Features/Live/Replay/LiveReplayStreamingService.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "Features/Replays/PendingReplayLaunchService.hpp"
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>

DEFINE_TYPE(ScoreSaber::Core, AppInstaller);

namespace ScoreSaber::Core
{
    void AppInstaller::InstallBindings()
    {
        auto container = Container;
        container->Bind<Core::Configuration::SettingsService*>()->AsSingle();
        container->Bind<Core::ScoreSaberRuntimeInfo*>()->AsSingle();
        container->Bind<Core::Presentation::ScoreSaberUIMaterials*>()->AsSingle();
        container->BindInterfacesAndSelfTo<Timing::ScoreSaberClock*>()->AsSingle()->NonLazy();
        container->Bind<Features::Live::Compete::Services::CompeteGameplayState*>()->AsSingle();
        container->Bind<Features::Live::Compete::Services::CompeteGameplayControl*>()->AsSingle();
        container->BindInterfacesAndSelfTo<Features::Live::Replay::LiveReplayStreamingService*>()->AsSingle()->NonLazy();
        container->Bind<Features::LocalPlays::Services::LocalPlayStore*>()->AsSingle();
        container->BindInterfacesAndSelfTo<Features::Realms::RealmSelection*>()->AsSingle()->NonLazy();
        container->Bind<ReplaySystem::PendingReplayLaunchService*>()->AsSingle();
    }
}
