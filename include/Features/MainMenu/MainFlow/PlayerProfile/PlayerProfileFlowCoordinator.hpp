#pragma once

#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerScoresViewController.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "Utils/Event.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <HMUI/FlowCoordinator.hpp>
#include <HMUI/ViewController.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile, PlayerProfileFlowCoordinator, HMUI::FlowCoordinator) {
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _lastFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(PlayerScoresViewController*, _scoresViewController);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Realms::RealmSelection*, _realms);

    DECLARE_INJECT_METHOD(void, Construct,
                          PlayerScoresViewController* scoresViewController,
                          Players::Services::GameSessionService* gameSessionService,
                          Realms::RealmSelection* realms);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidDeactivate, &HMUI::FlowCoordinator::DidDeactivate, bool removedFromHierarchy, bool screenSystemDisabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController* topViewController);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<GlobalNamespace::BeatmapLevel*, GlobalNamespace::BeatmapKey> MapSelected;
    Utils::Event<> RankingsSelected;

    void Prepare(const std::string& playerId, Data::PlayerPlaysTab initialTab = Data::PlayerPlaysTab::Top);
    void SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator);

  private:
    void LoadProfile();
    void HandleRealmChanged();

    std::string _playerId;
    bool _pendingProfileLoad = false;
    uint64_t _loadGen = 0;
    uint64_t _mapSelectedToken = 0;
    uint64_t _rankingsSelectedToken = 0;
    uint64_t _playerScoresSelectedToken = 0;
    uint64_t _realmChangedToken = 0;
};
