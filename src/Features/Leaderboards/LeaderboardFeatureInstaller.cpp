#include "Features/Leaderboards/LeaderboardFeatureInstaller.hpp"

#include "Features/Leaderboards/LeaderboardBeatmapController.hpp"
#include "Features/Leaderboards/LeaderboardInteractionController.hpp"
#include "Features/Leaderboards/LeaderboardStatusController.hpp"
#include "Features/Leaderboards/Services/BeatmapScoreTimelineService.hpp"
#include "Features/Leaderboards/Services/LeaderboardPlayerScoreCache.hpp"
#include "Features/Leaderboards/Services/LeaderboardQueryService.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenLoader.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"
#include "Features/Leaderboards/Services/MaxScoreCache.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/LeaderboardMenu.hpp"
#include "Features/Leaderboards/UI/PlayerPlaysFilterModal.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreDetailView.hpp"
#include "Features/SettingsMenu/SettingsModal.hpp"
#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/ConcreteIdBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards, LeaderboardFeatureInstaller);

namespace ScoreSaber::Features::Leaderboards
{
    void LeaderboardFeatureInstaller::InstallBindings()
    {
        auto container = Container;
        container->Bind<ScoreSaber::Utils::MaxScoreCache*>()->AsSingle();
        container->Bind<Services::BeatmapScoreTimelineService*>()->AsSingle();
        container->Bind<Services::LeaderboardPlayerScoreCache*>()->AsSingle();
        container->Bind<Services::LeaderboardQueryService*>()->AsSingle();
        container->Bind<Services::LeaderboardScreenLoader*>()->AsSingle();
        container->BindInterfacesAndSelfTo<Services::LeaderboardScreenSession*>()->AsSingle();
        container->Bind<LeaderboardBeatmapController*>()->AsSingle();
        container->Bind<LeaderboardInteractionController*>()->AsSingle();
        container->Bind<LeaderboardStatusController*>()->AsSingle();
        container->Bind<UI::LeaderboardDeviceIconService*>()->AsSingle();
        container->Bind<UI::LeaderboardMenu*>()->AsSingle();
        container->Bind<UI::PlayerPlaysFilterModal*>()->AsSingle();
        container->Bind<UI::ScoreDetails::ScoreDetailView*>()->AsSingle();
        container->Bind<Features::SettingsMenu::SettingsModal*>()->AsSingle();
    }
}
