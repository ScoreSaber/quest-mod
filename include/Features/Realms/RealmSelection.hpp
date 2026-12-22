#pragma once

#include "Core/Configuration/SettingsService.hpp"
#include "Features/Players/Domain/GameSession.hpp"
#include "Utils/Event.hpp"
#include "Utils/SafePtr.hpp"

#include <System/IDisposable.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <mutex>
#include <optional>

namespace ScoreSaber::Core::Api
{
    class ScoreSaberApiClient;
}

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Realms,
    RealmSelection,
    Il2CppObject,
    System::IDisposable*)
{
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Configuration::SettingsService*, _settings);
    DECLARE_CTOR(ctor, ScoreSaber::Core::Configuration::SettingsService* settings);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  public:
    struct Snapshot
    {
        std::optional<Data::GameSession> session;
        std::optional<int> id;
        int revision = 0;
        bool isPPv3 = false;
        bool requiresSession = false;
    };

    static SafePtr<RealmSelection> Current();
    static void OnSoftRestart();

    Utils::Event<> Changed;
    Utils::Event<> AccessChanged;

    std::optional<Data::GameSession> Session() const;
    std::optional<int> Id() const;
    int Revision() const;
    bool CanViewPPv3() const;
    bool IsPPv3() const;
    bool RequiresSession() const;
    Snapshot GetSnapshot() const;

    void RefreshSync(Core::Api::ScoreSaberApiClient& api, const std::optional<Data::GameSession>& session, bool notifySelectionChange = true);
    void RefreshAsync(std::optional<Data::GameSession> session, bool notifySelectionChange = true);
    void Select(bool ppv3);
    void Revoke(bool sessionExpired = false);

  private:
    struct EventDispatch
    {
        bool changed = false;
        bool accessChanged = false;
    };

    EventDispatch SetAccessLocked(std::optional<int> ppv3Id, bool publicPPv3 = false, bool playerChanged = false, bool notifySelectionChange = true);
    void Dispatch(EventDispatch dispatch);

    mutable std::mutex _mutex;
    std::optional<Data::GameSession> _session;
    std::optional<int> _mainId;
    std::optional<int> _ppv3Id;
    bool _publicPPv3 = false;
    std::optional<int> _id;
    int _revision = 0;
    uint64_t _discoveryGeneration = 0;
};
