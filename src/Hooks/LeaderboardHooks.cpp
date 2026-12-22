#include <GlobalNamespace/BeatmapLevelsModel.hpp>
#include <GlobalNamespace/LeaderboardTableView.hpp>
#include <GlobalNamespace/LevelCompletionResults.hpp>
#include <GlobalNamespace/LevelStatsView.hpp>
#include <GlobalNamespace/LoadingControl.hpp>
#include <GlobalNamespace/MenuTransitionsHelper.hpp>
#include <GlobalNamespace/MultiplayerLevelScenesTransitionSetupDataSO.hpp>
#include <GlobalNamespace/PlatformLeaderboardViewController.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <GlobalNamespace/StandardLevelScenesTransitionSetupDataSO.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <UnityEngine/GameObject.hpp>
#include <beatsaber-hook/shared/utils/hooking.hpp>
#include <bsml/shared/Helpers/getters.hpp>

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Features/Replays/PendingReplayLauncher.hpp"
#include "Features/ScoreSubmission/Services/ScoreSubmissionService.hpp"
#include "hooks.hpp"

using namespace HMUI;
using namespace GlobalNamespace;
using namespace ScoreSaber::UI::Other;

MAKE_AUTO_HOOK_MATCH(
    PlatformLeaderboardViewController_DidActivate,
    &GlobalNamespace::PlatformLeaderboardViewController::DidActivate, void,
    GlobalNamespace::PlatformLeaderboardViewController* self,
    bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)
{
    bool useScoreSaber = ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(self->_beatmapKey);
    if (useScoreSaber)
    {
        ScoreSaberLeaderboardView::EarlyDidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    }

    PlatformLeaderboardViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (useScoreSaber)
    {
        ScoreSaberLeaderboardView::DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    }
    else
    {
        ScoreSaberLeaderboardView::HideForUnsupportedMap(self);
    }
}

MAKE_AUTO_HOOK_MATCH(
    PlatformLeaderboardViewController_DidDeactivate,
    &GlobalNamespace::PlatformLeaderboardViewController::DidDeactivate, void,
    GlobalNamespace::PlatformLeaderboardViewController* self,
    bool removedFromHierarchy, bool screenSystemEnabling)
{
    PlatformLeaderboardViewController_DidDeactivate(self, removedFromHierarchy, screenSystemEnabling);
    ScoreSaberLeaderboardView::DidDeactivate();
}

MAKE_AUTO_HOOK_MATCH(
    PlatformLeaderboardViewController_Refresh,
    &GlobalNamespace::PlatformLeaderboardViewController::Refresh,
    void, GlobalNamespace::PlatformLeaderboardViewController* self,
    bool showLoadingIndicator, bool clear)
{
    if (!ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(self->_beatmapKey))
    {
        ScoreSaberLeaderboardView::HideForUnsupportedMap(self);
        PlatformLeaderboardViewController_Refresh(self, showLoadingIndicator, clear);
        return;
    }

    ScoreSaberLeaderboardView::EnsureActiveForSupportedMap(self);

    if (self->_loadingControl)
    {
        self->_loadingControl->Hide();
    }

    auto* beatmapLevelsModel = BSML::Helpers::GetDiContainer()->Resolve<BeatmapLevelsModel*>();
    BeatmapLevel* beatmapLevel = beatmapLevelsModel->GetBeatmapLevel(self->_beatmapKey.levelId);
    static int uniqueId = 0;
    ScoreSaberLeaderboardView::RefreshLeaderboard(beatmapLevel, self->_beatmapKey, self->_leaderboardTableView, self->getStaticF__scoresScope(), self->_loadingControl, ++uniqueId);
}

MAKE_AUTO_HOOK_MATCH(
    PlatformLeaderboardViewController_RefreshLevelStats,
    &GlobalNamespace::PlatformLeaderboardViewController::RefreshLevelStats,
    void, GlobalNamespace::PlatformLeaderboardViewController* self)
{
    if (ScoreSaberLeaderboardView::IsShowingForSupportedMap() && ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(self->_beatmapKey))
    {
        if (self->_levelStatsView)
        {
            self->_levelStatsView->get_gameObject()->SetActive(false);
        }
        return;
    }
    PlatformLeaderboardViewController_RefreshLevelStats(self);
}

MAKE_AUTO_HOOK_MATCH(
    PlatformLeaderboardViewController_HandleScopeSegmentedControlDidSelectCell,
    &GlobalNamespace::PlatformLeaderboardViewController::HandleScopeSegmentedControlDidSelectCell, void,
    PlatformLeaderboardViewController* self, SegmentedControl* segmentedControl, int cellNumber)
{
    if (!ScoreSaberLeaderboardView::IsShowingForSupportedMap() || !ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(self->_beatmapKey))
    {
        PlatformLeaderboardViewController_HandleScopeSegmentedControlDidSelectCell(self, segmentedControl, cellNumber);
        return;
    }
}

MAKE_AUTO_HOOK_MATCH(
    MenuTransitionsHelper_HandleMainGameSceneDidFinish,
    &GlobalNamespace::MenuTransitionsHelper::HandleMainGameSceneDidFinish, void,
    GlobalNamespace::MenuTransitionsHelper* self,
    GlobalNamespace::StandardLevelScenesTransitionSetupDataSO* standardLevelScenesTransitionSetupData,
    GlobalNamespace::LevelCompletionResults* levelCompletionResults)
{
    auto container = BSML::Helpers::GetDiContainer();
    if (container)
    {
        if (auto scoreSubmissionService = container->TryResolve<ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionService*>())
        {
            scoreSubmissionService->HandleStandardLevelFinished(standardLevelScenesTransitionSetupData, levelCompletionResults);
        }
        if (auto pendingReplayLauncher = container->TryResolve<ScoreSaber::ReplaySystem::PendingReplayLauncher*>())
        {
            pendingReplayLauncher->HandleStandardLevelFinished(standardLevelScenesTransitionSetupData, levelCompletionResults);
        }
    }
    MenuTransitionsHelper_HandleMainGameSceneDidFinish(self, standardLevelScenesTransitionSetupData, levelCompletionResults);
}

MAKE_AUTO_HOOK_MATCH(
    LeaderboardHooks_MenuTransitionsHelper_HandleMultiplayerLevelDidFinish,
    &GlobalNamespace::MenuTransitionsHelper::HandleMultiplayerLevelDidFinish, void,
    GlobalNamespace::MenuTransitionsHelper* self,
    GlobalNamespace::MultiplayerLevelScenesTransitionSetupDataSO* multiplayerLevelScenesTransitionSetupData,
    GlobalNamespace::MultiplayerResultsData* multiplayerResultsData)
{
    auto container = BSML::Helpers::GetDiContainer();
    if (container)
    {
        if (auto scoreSubmissionService = container->TryResolve<ScoreSaber::Features::ScoreSubmission::Services::ScoreSubmissionService*>())
        {
            scoreSubmissionService->HandleMultiplayerLevelFinished(multiplayerLevelScenesTransitionSetupData, multiplayerResultsData);
        }
    }
    LeaderboardHooks_MenuTransitionsHelper_HandleMultiplayerLevelDidFinish(self, multiplayerLevelScenesTransitionSetupData, multiplayerResultsData);
}
