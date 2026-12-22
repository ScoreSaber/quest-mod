#pragma once
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include "Features/Live/Compete/UI/FlowCoordinators/CompeteFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/About/AboutFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerProfileFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"
#include "Features/Players/Domain/GlobalPlayerScope.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/BeatmapLevelsModel.hpp>
#include <GlobalNamespace/LevelCollectionNavigationController.hpp>
#include <GlobalNamespace/LevelFilteringNavigationController.hpp>
#include <GlobalNamespace/MainFlowCoordinator.hpp>
#include <GlobalNamespace/PlayerDataModel.hpp>
#include <GlobalNamespace/SelectLevelCategoryViewController.hpp>
#include <GlobalNamespace/SoloFreePlayFlowCoordinator.hpp>
#include <HMUI/FlowCoordinator.hpp>
#include <System/IDisposable.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(ScoreSaber::Features::MainMenu, ScoreSaberMenuNavigator, System::Object, System::IDisposable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::MainFlowCoordinator*, _mainFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::SoloFreePlayFlowCoordinator*, _soloFreePlayFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::LevelFilteringNavigationController*, _levelFilteringNavigationController);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::LevelCollectionNavigationController*, _levelCollectionNavigationController);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::PlayerDataModel*, _playerDataModel);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapLevelsModel*, _beatmapLevelsModel);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator*, _scoreSaberFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(MainFlow::PlayerProfile::PlayerProfileFlowCoordinator*, _playerProfileFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(MainFlow::About::AboutFlowCoordinator*, _aboutFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(Live::Compete::UI::FlowCoordinators::CompeteFlowCoordinator*, _competeFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _competePresenter);

    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &System::IDisposable::Dispose);
    DECLARE_CTOR(ctor,
                 GlobalNamespace::MainFlowCoordinator* mainFlowCoordinator,
                 GlobalNamespace::SoloFreePlayFlowCoordinator* soloFreePlayFlowCoordinator,
                 GlobalNamespace::LevelFilteringNavigationController* levelFilteringNavigationController,
                 GlobalNamespace::LevelCollectionNavigationController* levelCollectionNavigationController,
                 GlobalNamespace::PlayerDataModel* playerDataModel,
                 GlobalNamespace::BeatmapLevelsModel* beatmapLevelsModel,
                 ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator* scoreSaberFlowCoordinator,
                 MainFlow::PlayerProfile::PlayerProfileFlowCoordinator* playerProfileFlowCoordinator,
                 MainFlow::About::AboutFlowCoordinator* aboutFlowCoordinator,
                 Live::Compete::UI::FlowCoordinators::CompeteFlowCoordinator* competeFlowCoordinator);

  public:
    void ShowMain();
    void ShowGlobalAroundPlayer();
    void ShowCountryAroundPlayer(int countryRank);
    void ShowRankings(Data::GlobalPlayerScope scope, int page = 1);
    void ShowMyProfile();
    void ShowPlayerProfile(const std::string& playerId, Data::PlayerPlaysTab initialTab = Data::PlayerPlaysTab::Top);
    void ShowAbout();
    void ShowCompete();
    void ShowMap(GlobalNamespace::BeatmapLevel* level, GlobalNamespace::BeatmapKey key);

  private:
    void ApplyLastSelectedDifficulty(GlobalNamespace::BeatmapDifficulty difficulty, GlobalNamespace::BeatmapCharacteristic characteristic);
    void SelectLevelInActiveSolo(GlobalNamespace::SelectLevelCategoryViewController::LevelCategory category, StringW packId, GlobalNamespace::BeatmapLevel* level, bool forceRefreshPack = false);
    void ScheduleDeferredMapSelection(GlobalNamespace::SelectLevelCategoryViewController::LevelCategory category, StringW packId, GlobalNamespace::BeatmapLevel* level, GlobalNamespace::BeatmapKey key);
    bool IsLevelSelected(GlobalNamespace::BeatmapLevel* level) const;
    void CompeteFlowDidFinish();
    static bool IsInFlowHierarchy(HMUI::FlowCoordinator* root, HMUI::FlowCoordinator* target);
    void DismissChildFlowCoordinators(HMUI::FlowCoordinator* root);
    static HMUI::FlowCoordinator* DeepestChildFlowCoordinator(HMUI::FlowCoordinator* root);

    uint64_t _competeFinishToken = 0;
    uint64_t _profileMapToken = 0;
    uint64_t _profileRankingsToken = 0;
    uint64_t _rankingsScoresToken = 0;
    uint64_t _selectGen = 0;
};
