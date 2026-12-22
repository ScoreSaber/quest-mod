#include "Features/Replays/Installers/ImberInstaller.hpp"

#include "Features/Replays/ReplayStateRegistry.hpp"
#include "Features/Replays/UI/ImberManager.hpp"
#include "Features/Replays/UI/ImberUIPositionController.hpp"
#include "Features/Replays/UI/ReplayHandPanel.hpp"
#include "Features/Replays/UI/SpectateAreaController.hpp"

#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/ConcreteIdBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>
#include <lapiz/shared/utilities/ZenjectExtensions.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem::Installers, ImberInstaller);

using namespace Lapiz::Zenject::ZenjectExtensions;

namespace ScoreSaber::ReplaySystem::Installers
{
    void ImberInstaller::InstallBindings()
    {
        if (ScoreSaber::ReplaySystem::ReplayStateRegistry::IsModernPlaybackEnabled())
        {
            auto container = Container;
            container->BindInterfacesTo<UI::ImberManager*>()->AsSingle();
            container->BindInterfacesAndSelfTo<UI::ImberUIPositionController*>()->AsSingle();
            FromNewComponentAsViewController(container->Bind<UI::ReplayHandPanel*>())->AsSingle();
            container->BindInterfacesAndSelfTo<UI::SpectateAreaController*>()->AsSingle();
        }
    }
}
