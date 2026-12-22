#include "Features/Replays/Installers/PlaybackInstaller.hpp"

#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Replays/Playback/ComboPlayer.hpp"
#include "Features/Replays/Playback/EnergyPlayer.hpp"
#include "Features/Replays/Playback/HeightPlayer.hpp"
#include "Features/Replays/Playback/MultiplierPlayer.hpp"
#include "Features/Replays/Playback/NotePlayer.hpp"
#include "Features/Replays/Playback/PosePlayer.hpp"
#include "Features/Replays/Playback/ReplayCutEffects.hpp"
#include "Features/Replays/Playback/ReplayTimeSyncController.hpp"
#include "Features/Replays/Playback/ScorePlayer.hpp"
#include "Features/Replays/ReplayPlaybackContext.hpp"
#include "Features/Replays/ReplayStateRegistry.hpp"
#include "Features/Replays/UI/ReplayLoop.hpp"
#include "Features/Replays/UI/ReplayStatsReporter.hpp"
#include "Features/Replays/UI/ReplayTimelineData.hpp"
#include "Features/Replays/UI/ReplayUISprites.hpp"

#include <GlobalNamespace/PlayerSpecificSettings.hpp>
#include <Zenject/ConcreteBinderGeneric_1.hpp>
#include <Zenject/ConcreteIdBinderGeneric_1.hpp>
#include <Zenject/DiContainer.hpp>
#include <Zenject/FromBinderNonGeneric.hpp>

DEFINE_TYPE(ScoreSaber::ReplaySystem::Installers, PlaybackInstaller);

namespace ScoreSaber::ReplaySystem::Installers
{
    void PlaybackInstaller::ctor(GlobalNamespace::GameplayCoreSceneSetupData* gameplayCoreSceneSetupData)
    {
        _gameplayCoreSceneSetupData = gameplayCoreSceneSetupData;
    }

    void PlaybackInstaller::InstallBindings()
    {
        if (ScoreSaber::ReplaySystem::ReplayStateRegistry::IsModernPlaybackEnabled())
        {
            auto container = Container;
            Playback::ReplayCutEffects::SetReduceDebris(_gameplayCoreSceneSetupData->playerSpecificSettings->reduceDebris);
            container->Bind<ReplayPlaybackContext*>()->AsSingle();
            container->BindInterfacesAndSelfTo<Playback::PosePlayer*>()->AsSingle();
            container->BindInterfacesAndSelfTo<Playback::NotePlayer*>()->AsSingle();
            container->Bind<Playback::EnergyPlayer*>()->AsSingle();
            container->BindInterfacesAndSelfTo<Playback::ScorePlayer*>()->AsSingle();
            if (_gameplayCoreSceneSetupData->playerSpecificSettings->automaticPlayerHeight)
                container->BindInterfacesAndSelfTo<Playback::HeightPlayer*>()->AsSingle();

            container->Bind<Playback::ComboPlayer*>()->AsSingle();
            container->Bind<Playback::MultiplierPlayer*>()->AsSingle();
            container->BindInterfacesAndSelfTo<Playback::ReplayTimeSyncController*>()->AsSingle();
            container->Bind<UI::ReplayTimelineData*>()->AsSingle();
            container->BindInterfacesAndSelfTo<UI::ReplayLoop*>()->AsSingle();
            container->BindInterfacesAndSelfTo<Core::Presentation::UIAnimator*>()->AsSingle();
            container->Bind<UI::ReplayUISprites*>()->AsSingle();
            container->BindInterfacesAndSelfTo<UI::ReplayStatsReporter*>()->AsSingle();
        }
    }
}
