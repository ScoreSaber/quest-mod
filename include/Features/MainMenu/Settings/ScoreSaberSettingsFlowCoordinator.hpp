#pragma once

#include "Core/Configuration/SettingsService.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include <HMUI/FlowCoordinator.hpp>
#include <HMUI/ViewController.hpp>
#include "Features/MainMenu/Settings/ViewControllers/MainSettingsViewController.hpp"
#include <UnityEngine/GameObject.hpp>
#include <custom-types/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::UI::FlowCoordinators, ScoreSaberSettingsFlowCoordinator, HMUI::FlowCoordinator) {
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController* topViewController);

    DECLARE_INSTANCE_FIELD_DEFAULT(UnityW<ScoreSaber::UI::ViewControllers::MainSettingsViewController>, mainSettingsViewController, nullptr);
    DECLARE_INSTANCE_FIELD_DEFAULT(UnityW<HMUI::FlowCoordinator>, presentingFlowCoordinator, nullptr);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Configuration::SettingsService*, _settingsService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession*, _leaderboardSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::LocalPlayerPanelSession*, _localPlayerPanelSession);

    DECLARE_CTOR(ctor,
                 ScoreSaber::UI::ViewControllers::MainSettingsViewController* mainSettingsViewController,
                 ScoreSaber::Core::Configuration::SettingsService* settingsService,
                 ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession,
                 ScoreSaber::Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession);

  public:
    void SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator);
};
