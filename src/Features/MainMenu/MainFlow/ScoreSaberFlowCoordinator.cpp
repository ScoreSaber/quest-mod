#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"
#include <HMUI/ViewController.hpp>
#include <bsml/shared/Helpers/creation.hpp>

DEFINE_TYPE(ScoreSaber::UI::FlowCoordinators, ScoreSaberFlowCoordinator);

using namespace UnityEngine;
using namespace UnityEngine::UI;
using namespace HMUI;
using namespace BSML::Helpers;

namespace ScoreSaber::UI::FlowCoordinators
{
    void ScoreSaberFlowCoordinator::ctor(ScoreSaber::UI::ViewControllers::FAQViewController* faqViewController,
                                         ScoreSaber::UI::ViewControllers::TeamViewController* teamViewController,
                                         ScoreSaber::UI::ViewControllers::GlobalViewController* globalViewController)
    {
        INVOKE_CTOR();
        this->faqViewController = faqViewController;
        this->teamViewController = teamViewController;
        this->globalViewController = globalViewController;
    }

    void ScoreSaberFlowCoordinator::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)
    {
        if (firstActivation)
        {
            if (!globalViewController)
            {
                globalViewController = CreateViewController<ScoreSaber::UI::ViewControllers::GlobalViewController*>();
            }
            if (!faqViewController)
            {
                faqViewController = CreateViewController<ScoreSaber::UI::ViewControllers::FAQViewController*>();
            }
            if (!teamViewController)
            {
                teamViewController = CreateViewController<ScoreSaber::UI::ViewControllers::TeamViewController*>();
            }

            SetTitle("ScoreSaber", ViewController::AnimationType::Out);
            showBackButton = true;
            ProvideInitialViewControllers(globalViewController, teamViewController, faqViewController, nullptr, nullptr);
        }
        // HACK: if we don't do this the viewcontroller remains active when returning to the main song menu (don't ask me why)
        faqViewController->gameObject->SetActive(true);
    }

    void ScoreSaberFlowCoordinator::BackButtonWasPressed(HMUI::ViewController* topViewController)
    {
        // HACK: if we don't do this the viewcontroller remains active when returning to the main song menu (don't ask me why)
        faqViewController->gameObject->SetActive(false);
        HMUI::FlowCoordinator* flowCoordinator = nullptr;
        if (presentingFlowCoordinator)
        {
            flowCoordinator = presentingFlowCoordinator.unsafePtr();
        }
        else if (this->_parentFlowCoordinator)
        {
            flowCoordinator = this->_parentFlowCoordinator.unsafePtr();
        }
        if (flowCoordinator)
        {
            flowCoordinator->DismissFlowCoordinator(this, ViewController::AnimationDirection::Horizontal, nullptr, false);
        }
    }

    void ScoreSaberFlowCoordinator::SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator)
    {
        presentingFlowCoordinator = flowCoordinator;
    }
}
