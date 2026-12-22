#pragma once
#include <System/Object.hpp>

#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"

#include <HMUI/ModalView.hpp>
#include <System/zzzz__Object_def.hpp>
#include <UnityEngine/Transform.hpp>
#include <bsml/shared/BSML/Components/Settings/ToggleSetting.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, PlayerPlaysFilterModal, System::Object)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession*, _leaderboardSession);

    DECLARE_INSTANCE_FIELD(UnityW<HMUI::ModalView>, _modal);
    DECLARE_INSTANCE_FIELD(UnityW<BSML::ToggleSetting>, _clearsToggle);
    DECLARE_INSTANCE_FIELD(UnityW<BSML::ToggleSetting>, _restartsToggle);
    DECLARE_INSTANCE_FIELD(UnityW<BSML::ToggleSetting>, _quitsToggle);
    DECLARE_INSTANCE_FIELD(UnityW<BSML::ToggleSetting>, _failsToggle);

    DECLARE_CTOR(ctor, ScoreSaber::Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession);

    DECLARE_INSTANCE_METHOD(void, Close);
    DECLARE_INSTANCE_METHOD(bool, get_showClears);
    DECLARE_INSTANCE_METHOD(void, set_showClears, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showRestarts);
    DECLARE_INSTANCE_METHOD(void, set_showRestarts, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showQuits);
    DECLARE_INSTANCE_METHOD(void, set_showQuits, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showFails);
    DECLARE_INSTANCE_METHOD(void, set_showFails, bool value);

  public:
    std::function<void(Data::PlayerPlaysFilter)> FilterChanged;

    void Show(UnityEngine::Transform* parent);
    void Hide(bool animated = false);

  private:
    std::shared_ptr<BSML::BSMLParser> _parser;
    bool _syncing = false;
    void SyncToggles();
    void UpdateFilter(Data::PlayerPlaysFilter next);
};
