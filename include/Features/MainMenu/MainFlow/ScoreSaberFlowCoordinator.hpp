#pragma once

#include "Features/MainMenu/MainFlow/GlobalLeaderboard/GlobalViewController.hpp"
#include "Features/Players/Domain/GlobalPlayerScope.hpp"
#include "Utils/Event.hpp"

#include <HMUI/FlowCoordinator.hpp>
#include <HMUI/ViewController.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::UI::FlowCoordinators, ScoreSaberFlowCoordinator, HMUI::FlowCoordinator) {
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::FlowCoordinator*, _lastFlowCoordinator);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::UI::ViewControllers::GlobalViewController*, _globalViewController);

    DECLARE_INJECT_METHOD(void, Construct, ScoreSaber::UI::ViewControllers::GlobalViewController* globalViewController);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController* topViewController);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    ScoreSaber::Utils::Event<const std::string&> PlayerScoresSelected;

    void Prepare(ScoreSaber::Data::GlobalPlayerScope scope, int page = 1);
    void SetPresentingFlowCoordinator(HMUI::FlowCoordinator* flowCoordinator);

  private:
    uint64_t _scoresSelectedToken = 0;
};
