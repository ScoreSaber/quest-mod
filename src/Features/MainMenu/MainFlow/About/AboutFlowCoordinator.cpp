#include "Features/MainMenu/MainFlow/About/AboutFlowCoordinator.hpp"

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::About, AboutFlowCoordinator);

namespace ScoreSaber::Features::MainMenu::MainFlow::About
{
    void AboutFlowCoordinator::ctor()
    {
        INVOKE_CTOR();
        HMUI::FlowCoordinator::_ctor();
    }

    void AboutFlowCoordinator::Construct(
        AboutViewController* aboutViewController,
        ScoreSaber::UI::ViewControllers::TeamViewController* teamViewController)
    {
        _aboutViewController = aboutViewController;
        _teamViewController = teamViewController;
        if (_aboutViewController)
        {
            _teamSelectedToken = _aboutViewController->TeamSelected.Add([this]() { OnTeamSelected(); });
        }
    }

    void AboutFlowCoordinator::SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator)
    {
        _lastFlowCoordinator = flowCoordinator;
    }

    void AboutFlowCoordinator::DidActivate(bool firstActivation, bool, bool)
    {
        if (firstActivation)
        {
            SetTitle("About ScoreSaber", HMUI::ViewController::AnimationType::In);
            set_showBackButton(true);
            ProvideInitialViewControllers(_aboutViewController, nullptr, nullptr, nullptr, nullptr);
        }
    }

    void AboutFlowCoordinator::BackButtonWasPressed(HMUI::ViewController* topViewController)
    {
        if (topViewController == _teamViewController)
        {
            SetTitle("About ScoreSaber", HMUI::ViewController::AnimationType::In);
            DismissViewController(_teamViewController, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
            return;
        }

        SetLeftScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        SetRightScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        if (_lastFlowCoordinator)
        {
            _lastFlowCoordinator->DismissFlowCoordinator(this, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
        }
    }

    void AboutFlowCoordinator::OnTeamSelected()
    {
        if (get_topViewController() == _teamViewController || !_teamViewController) return;
        SetTitle("Team & Contributors", HMUI::ViewController::AnimationType::In);
        PresentViewController(_teamViewController, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false);
    }

    void AboutFlowCoordinator::OnDestroy()
    {
        if (_aboutViewController && _teamSelectedToken != 0)
        {
            _aboutViewController->TeamSelected.Remove(_teamSelectedToken);
            _teamSelectedToken = 0;
        }
    }
}
