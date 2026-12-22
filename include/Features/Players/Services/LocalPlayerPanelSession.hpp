#pragma once

#include "Features/Players/Domain/LocalPlayerPanelState.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Realms/RealmSelection.hpp"

#include <System/IDisposable.hpp>
#include <beatsaber-hook/shared/utils/typedefs.h>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <functional>
#include <mutex>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Players::Services,
    LocalPlayerPanelSession,
    Il2CppObject,
    System::IDisposable*)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Realms::RealmSelection*, _realms);
    DECLARE_CTOR(ctor,
                 ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                 ScoreSaber::Features::Realms::RealmSelection* realms);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  public:
    using StateChangedCallback = std::function<void(ScoreSaber::Data::LocalPlayerPanelState)>;

    ScoreSaber::Data::LocalPlayerPanelState Load();
    void Refresh(std::function<void(ScoreSaber::Data::LocalPlayerPanelState)> finished = nullptr, bool clearPlayer = false);
    void ApplyCurrentSettings();
    void Clear();
    ScoreSaber::Data::LocalPlayerPanelState CurrentState() const;
    void SetStateChangedCallback(StateChangedCallback callback);

  private:
    void Publish(ScoreSaber::Data::LocalPlayerPanelState state);

    mutable std::mutex _mutex;
    ScoreSaber::Data::LocalPlayerPanelState _currentState;
    StateChangedCallback _stateChanged;
    uint64_t _refreshGen = 0;
    uint64_t _realmChangedToken = 0;
};
