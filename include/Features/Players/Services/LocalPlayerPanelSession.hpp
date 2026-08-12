#pragma once

#include "Features/Players/Domain/LocalPlayerPanelState.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/PlayerProfileService.hpp"

#include <beatsaber-hook/shared/utils/typedefs.h>
#include <custom-types/shared/macros.hpp>
#include <functional>
#include <lapiz/shared/macros.hpp>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Players::Services, LocalPlayerPanelSession, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::PlayerProfileService*, _playerProfileService);
    DECLARE_CTOR(ctor,
                 ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                 ScoreSaber::Features::Players::Services::PlayerProfileService* playerProfileService);

  public:
    using StateChangedCallback = std::function<void(ScoreSaber::Data::LocalPlayerPanelState)>;

    ScoreSaber::Data::LocalPlayerPanelState Load();
    void Refresh(std::function<void(ScoreSaber::Data::LocalPlayerPanelState)> finished);
    void ApplyCurrentSettings();
    ScoreSaber::Data::LocalPlayerPanelState CurrentState() const;
    void SetStateChangedCallback(StateChangedCallback callback);

  private:
    void Publish(ScoreSaber::Data::LocalPlayerPanelState state);

    ScoreSaber::Data::LocalPlayerPanelState _currentState;
    StateChangedCallback _stateChanged;
};
