#include "MainInstaller.hpp"

#include "Features/Leaderboards/Multiplayer/ScoreSaberMultiplayerInitializer.hpp"
#include "Features/Leaderboards/Multiplayer/ScoreSaberMultiplayerLevelSelectionLeaderboardFlowManager.hpp"
#include "Features/Leaderboards/Multiplayer/ScoreSaberMultiplayerResultsLeaderboardFlowManager.hpp"
#include "Features/Leaderboards/LeaderboardFeatureInstaller.hpp"
#include "Features/Live/LiveFeatureInstaller.hpp"
#include "Features/MainMenu/MainMenuFeatureInstaller.hpp"
#include "Features/Players/PlayersFeatureInstaller.hpp"
#include "Features/Replays/ReplayFeatureInstaller.hpp"
#include "Features/ScoreSubmission/ScoreSubmissionFeatureInstaller.hpp"
#include "Core/BeatSaver/BeatSaverService.hpp"
#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>

DEFINE_TYPE(ScoreSaber, MainInstaller);

namespace ScoreSaber
{
    void MainInstaller::InstallBindings()
    {
        auto container = Container;
        container->Bind<Core::Configuration::SettingsService*>()->AsSingle();
        container->Bind<Core::BeatSaver::BeatSaverService*>()->AsSingle();
        container->BindInterfacesAndSelfTo<Core::Presentation::RemoteImageService*>()->AsSingle();
        container->Bind<Core::Presentation::ScoreSaberUIMaterials*>()->AsSingle();
        container->Install<Features::Players::PlayersFeatureInstaller*>();
        container->Install<ReplaySystem::ReplayFeatureInstaller*>();
        container->Install<Features::Leaderboards::LeaderboardFeatureInstaller*>();
        container->Install<Features::Live::LiveFeatureInstaller*>();
        container->Install<Features::MainMenu::MainMenuFeatureInstaller*>();
        container->Install<Features::ScoreSubmission::ScoreSubmissionFeatureInstaller*>();
        container->BindInterfacesTo<UI::Multiplayer::ScoreSaberMultiplayerInitializer*>()->AsSingle();
        container->BindInterfacesTo<UI::Multiplayer::ScoreSaberMultiplayerLevelSelectionLeaderboardFlowManager*>()->AsSingle();
        container->BindInterfacesTo<UI::Multiplayer::ScoreSaberMultiplayerResultsLeaderboardFlowManager*>()->AsSingle();
    }
} // namespace ScoreSaber
