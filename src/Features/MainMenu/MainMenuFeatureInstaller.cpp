#include "Features/MainMenu/MainMenuFeatureInstaller.hpp"

#include "Features/MainMenu/MainFlow/About/AboutFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/About/AboutViewController.hpp"
#include "Features/MainMenu/MainFlow/GlobalLeaderboard/GlobalViewController.hpp"
#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerProfileFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerScoresViewController.hpp"
#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/Teams/UI/TeamViewController.hpp"
#include "Features/MainMenu/ScoreSaberMenuNavigator.hpp"

#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/ConcreteIdBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>
#include <lapiz/shared/utilities/ZenjectExtensions.hpp>

DEFINE_TYPE(ScoreSaber::Features::MainMenu, MainMenuFeatureInstaller);

using namespace Lapiz::Zenject::ZenjectExtensions;

namespace ScoreSaber::Features::MainMenu
{
    void MainMenuFeatureInstaller::InstallBindings()
    {
        auto container = Container;
        FromNewComponentAsViewController(container->Bind<ScoreSaber::UI::ViewControllers::TeamViewController*>())->AsSingle();
        FromNewComponentAsViewController(container->Bind<ScoreSaber::UI::ViewControllers::GlobalViewController*>())->AsSingle();
        FromNewComponentAsViewController(container->Bind<MainFlow::PlayerProfile::PlayerScoresViewController*>())->AsSingle();
        FromNewComponentAsViewController(container->Bind<MainFlow::About::AboutViewController*>())->AsSingle();

        FromNewComponentOnNewGameObject(container->Bind<ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator*>())->AsSingle();
        FromNewComponentOnNewGameObject(container->Bind<MainFlow::PlayerProfile::PlayerProfileFlowCoordinator*>())->AsSingle();
        FromNewComponentOnNewGameObject(container->Bind<MainFlow::About::AboutFlowCoordinator*>())->AsSingle();
        container->BindInterfacesAndSelfTo<ScoreSaberMenuNavigator*>()->AsSingle();
    }
}
