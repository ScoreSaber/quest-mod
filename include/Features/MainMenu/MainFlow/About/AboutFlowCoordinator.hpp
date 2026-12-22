#pragma once

#include "Features/MainMenu/MainFlow/About/AboutViewController.hpp"
#include "Features/MainMenu/MainFlow/Teams/UI/TeamViewController.hpp"

#include <HMUI/FlowCoordinator.hpp>
#include <HMUI/ViewController.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::MainMenu::MainFlow::About, AboutFlowCoordinator, HMUI::FlowCoordinator) {
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _lastFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(AboutViewController*, _aboutViewController);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::UI::ViewControllers::TeamViewController*, _teamViewController);

    DECLARE_INJECT_METHOD(void, Construct,
                          AboutViewController* aboutViewController,
                          ScoreSaber::UI::ViewControllers::TeamViewController* teamViewController);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController* topViewController);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    void SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator);

  private:
    void OnTeamSelected();

    uint64_t _teamSelectedToken = 0;
};
