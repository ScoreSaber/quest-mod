#include "Features/MainMenu/MainMenuFeatureInstaller.hpp"

#include "Features/MainMenu/MainFlow/FAQ/FAQViewController.hpp"
#include "Features/MainMenu/MainFlow/GlobalLeaderboard/GlobalViewController.hpp"
#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/Teams/UI/TeamViewController.hpp"
#include "Features/MainMenu/ScoreSaberMenuNavigator.hpp"
#include "Features/MainMenu/Settings/ScoreSaberSettingsFlowCoordinator.hpp"
#include "Features/MainMenu/Settings/ViewControllers/MainSettingsViewController.hpp"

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
        FromNewComponentAsViewController(container->Bind<ScoreSaber::UI::ViewControllers::FAQViewController*>())->AsSingle();
        FromNewComponentAsViewController(container->Bind<ScoreSaber::UI::ViewControllers::GlobalViewController*>())->AsSingle();
        FromNewComponentAsViewController(container->Bind<ScoreSaber::UI::ViewControllers::MainSettingsViewController*>())->AsSingle();

        FromNewComponentOnNewGameObject(container->Bind<ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator*>())->AsSingle();
        FromNewComponentOnNewGameObject(container->Bind<ScoreSaber::UI::FlowCoordinators::ScoreSaberSettingsFlowCoordinator*>())->AsSingle();
        container->Bind<ScoreSaberMenuNavigator*>()->AsSingle();
    }
}
