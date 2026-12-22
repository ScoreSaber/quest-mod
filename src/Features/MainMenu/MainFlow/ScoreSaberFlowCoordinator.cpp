#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"

DEFINE_TYPE(ScoreSaber::UI::FlowCoordinators, ScoreSaberFlowCoordinator);

namespace ScoreSaber::UI::FlowCoordinators
{
    void ScoreSaberFlowCoordinator::ctor()
    {
        INVOKE_CTOR();
        HMUI::FlowCoordinator::_ctor();
    }

    void ScoreSaberFlowCoordinator::Construct(ScoreSaber::UI::ViewControllers::GlobalViewController* globalViewController)
    {
        _globalViewController = globalViewController;
        if (_globalViewController)
        {
            _scoresSelectedToken = _globalViewController->PlayerScoresSelected.Add([this](const std::string& playerId) {
                PlayerScoresSelected.Invoke(playerId);
            });
        }
    }

    void ScoreSaberFlowCoordinator::Prepare(ScoreSaber::Data::GlobalPlayerScope scope, int page)
    {
        if (_globalViewController)
        {
            _globalViewController->Prepare(scope, page);
        }
    }

    void ScoreSaberFlowCoordinator::SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator)
    {
        _lastFlowCoordinator = flowCoordinator;
    }

    void ScoreSaberFlowCoordinator::DidActivate(bool firstActivation, bool, bool)
    {
        if (firstActivation)
        {
            SetTitle("ScoreSaber", HMUI::ViewController::AnimationType::In);
            set_showBackButton(true);
            ProvideInitialViewControllers(_globalViewController, nullptr, nullptr, nullptr, nullptr);
        }
    }

    void ScoreSaberFlowCoordinator::BackButtonWasPressed(HMUI::ViewController*)
    {
        SetLeftScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        SetRightScreenViewController(nullptr, HMUI::ViewController::AnimationType::None);
        if (_lastFlowCoordinator)
        {
            _lastFlowCoordinator->DismissFlowCoordinator(this, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
        }
    }

    void ScoreSaberFlowCoordinator::OnDestroy()
    {
        if (_globalViewController && _scoresSelectedToken != 0)
        {
            _globalViewController->PlayerScoresSelected.Remove(_scoresSelectedToken);
            _scoresSelectedToken = 0;
        }
    }
}
