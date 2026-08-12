#include "Features/MainMenu/Settings/ScoreSaberSettingsFlowCoordinator.hpp"

#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"

#include <bsml/shared/Helpers/creation.hpp>
#include <HMUI/ViewController.hpp>

DEFINE_TYPE(ScoreSaber::UI::FlowCoordinators, ScoreSaberSettingsFlowCoordinator);

using namespace UnityEngine;
using namespace UnityEngine::UI;
using namespace HMUI;
using namespace BSML::Helpers;
using namespace ScoreSaber::UI::Other;

namespace ScoreSaber::UI::FlowCoordinators
{
    void ScoreSaberSettingsFlowCoordinator::ctor(ScoreSaber::UI::ViewControllers::MainSettingsViewController* mainSettingsViewController,
                                                 ScoreSaber::Core::Configuration::SettingsService* settingsService,
                                                 ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession,
                                                 ScoreSaber::Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession)
    {
        INVOKE_CTOR();
        this->mainSettingsViewController = mainSettingsViewController;
        _settingsService = settingsService;
        _leaderboardSession = leaderboardSession;
        _localPlayerPanelSession = localPlayerPanelSession;
    }

    void ScoreSaberSettingsFlowCoordinator::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)
    {
        if (firstActivation)
        {
            SetTitle("ScoreSaber Settings", ViewController::AnimationType::In);
            showBackButton = true;
            if (!mainSettingsViewController)
            {
                mainSettingsViewController = CreateViewController<ScoreSaber::UI::ViewControllers::MainSettingsViewController*>();
            }

            ProvideInitialViewControllers(mainSettingsViewController, nullptr, nullptr, nullptr, nullptr);
        }
    }

    void ScoreSaberSettingsFlowCoordinator::BackButtonWasPressed(HMUI::ViewController* topViewController)
    {
        SetLeftScreenViewController(nullptr, ViewController::AnimationType::None);
        SetRightScreenViewController(nullptr, ViewController::AnimationType::None);
        _settingsService->Save();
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
        if (_leaderboardSession)
        {
            _leaderboardSession->RefreshFromFirstPage();
        }
        ScoreSaberLeaderboardView::RefreshLeaderboard();
        if (_localPlayerPanelSession)
        {
            _localPlayerPanelSession->ApplyCurrentSettings();
        }
    }

    void ScoreSaberSettingsFlowCoordinator::SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator)
    {
        presentingFlowCoordinator = flowCoordinator;
    }
}
