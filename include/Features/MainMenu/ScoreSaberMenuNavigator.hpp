#pragma once

#include "Features/Live/Compete/UI/FlowCoordinators/CompeteFlowCoordinator.hpp"
#include "Features/MainMenu/MainFlow/ScoreSaberFlowCoordinator.hpp"
#include "Features/MainMenu/Settings/ScoreSaberSettingsFlowCoordinator.hpp"

#include <GlobalNamespace/MainFlowCoordinator.hpp>
#include <HMUI/FlowCoordinator.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::MainMenu, ScoreSaberMenuNavigator, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::MainFlowCoordinator*, _mainFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator*, _scoreSaberFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::UI::FlowCoordinators::ScoreSaberSettingsFlowCoordinator*, _settingsFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(::ScoreSaber::Features::Live::Compete::UI::FlowCoordinators::CompeteFlowCoordinator*, _competeFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _activeTournamentFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _tournamentPresentingFlowCoordinator);
    DECLARE_CTOR(ctor,
                 GlobalNamespace::MainFlowCoordinator* mainFlowCoordinator,
                 ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator* scoreSaberFlowCoordinator,
                 ScoreSaber::UI::FlowCoordinators::ScoreSaberSettingsFlowCoordinator* settingsFlowCoordinator,
                 ::ScoreSaber::Features::Live::Compete::UI::FlowCoordinators::CompeteFlowCoordinator* competeFlowCoordinator);

  public:
    void ShowMain();
    void ShowSettings();
    void ShowCompete();

  private:
    HMUI::FlowCoordinator* ActiveFlowCoordinator();
    void Present(HMUI::FlowCoordinator* activeFlowCoordinator, HMUI::FlowCoordinator* flowCoordinator);
    void PresentTournamentFlow(HMUI::FlowCoordinator* flowCoordinator);
    void TournamentFlowDidFinish();
};
