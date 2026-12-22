#include "Features/Realms/RealmSelection.hpp"

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Data/Private/Settings.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <cmath>
#include <limits>
#include <utility>

DEFINE_TYPE(ScoreSaber::Features::Realms, RealmSelection);

namespace ScoreSaber::Features::Realms
{
    namespace
    {
        std::mutex currentMutex;
        SafePtr<RealmSelection> currentInstance;

        std::optional<int> RealmId(const Core::Api::Generated::RealmSummary* realm)
        {
            if (!realm || realm->Id <= 0.0 || realm->Id > static_cast<double>(std::numeric_limits<int>::max()))
            {
                return std::nullopt;
            }
            if (std::floor(realm->Id) != realm->Id)
            {
                return std::nullopt;
            }
            return static_cast<int>(realm->Id);
        }

        const Core::Api::Generated::RealmSummary* FindPPv3(const std::vector<Core::Api::Generated::RealmSummary>& realms)
        {
            for (const auto& realm : realms)
            {
                if (realm.Name == "PPv3")
                {
                    return &realm;
                }
            }
            return nullptr;
        }

        const Core::Api::Generated::RealmSummary* FindMain(const std::vector<Core::Api::Generated::RealmSummary>& realms)
        {
            const Core::Api::Generated::RealmSummary* best = nullptr;
            for (const auto& realm : realms)
            {
                if (realm.Name == "PPv3" || realm.EndDate.has_value())
                {
                    continue;
                }
                if (!best || realm.StartDate < best->StartDate)
                {
                    best = &realm;
                }
            }
            return best;
        }
    }

    SafePtr<RealmSelection> RealmSelection::Current()
    {
        std::lock_guard lock(currentMutex);
        return currentInstance;
    }

    void RealmSelection::OnSoftRestart()
    {
        SafePtr<RealmSelection> existing;
        {
            std::lock_guard lock(currentMutex);
            if (currentInstance)
            {
                existing = currentInstance.ptr();
                currentInstance = nullptr;
            }
        }
        if (existing)
        {
            existing->Revoke(true);
        }
    }

    void RealmSelection::ctor(Core::Configuration::SettingsService* settings)
    {
        INVOKE_CTOR();
        _settings = settings;
        std::lock_guard lock(currentMutex);
        currentInstance = this;
    }

    void RealmSelection::Dispose()
    {
        {
            std::lock_guard lock(_mutex);
            ++_discoveryGeneration;
        }
        std::lock_guard lock(currentMutex);
        if (currentInstance && currentInstance.ptr() == this)
        {
            currentInstance = nullptr;
        }
    }

    std::optional<Data::GameSession> RealmSelection::Session() const
    {
        std::lock_guard lock(_mutex);
        return _session;
    }

    std::optional<int> RealmSelection::Id() const
    {
        std::lock_guard lock(_mutex);
        return _id;
    }

    int RealmSelection::Revision() const
    {
        std::lock_guard lock(_mutex);
        return _revision;
    }

    bool RealmSelection::CanViewPPv3() const
    {
        std::lock_guard lock(_mutex);
        return _ppv3Id.has_value();
    }

    bool RealmSelection::IsPPv3() const
    {
        std::lock_guard lock(_mutex);
        return _ppv3Id.has_value() && _id == _ppv3Id;
    }

    bool RealmSelection::RequiresSession() const
    {
        std::lock_guard lock(_mutex);
        return _ppv3Id.has_value() && _id == _ppv3Id && !_publicPPv3;
    }

    RealmSelection::Snapshot RealmSelection::GetSnapshot() const
    {
        std::lock_guard lock(_mutex);
        Snapshot snapshot;
        snapshot.session = _session;
        snapshot.id = _id;
        snapshot.revision = _revision;
        snapshot.isPPv3 = _ppv3Id.has_value() && _id == _ppv3Id;
        snapshot.requiresSession = snapshot.isPPv3 && !_publicPPv3;
        return snapshot;
    }

    void RealmSelection::RefreshSync(Core::Api::ScoreSaberApiClient& api, const std::optional<Data::GameSession>& session, bool notifySelectionChange)
    {
        uint64_t generation = 0;
        std::optional<int> mainId;
        EventDispatch playerDispatch;
        {
            std::lock_guard lock(_mutex);
            generation = ++_discoveryGeneration;
            bool playerChanged = _session.has_value() && (!session.has_value() || _session->playerId != session->playerId);
            _session = session;
            mainId = _mainId;
            if (playerChanged)
            {
                playerDispatch = SetAccessLocked(std::nullopt, false, true, true);
            }
        }
        Dispatch(playerDispatch);

        if (!session.has_value())
        {
            return;
        }

        std::optional<int> ppv3Id;
        bool publicPPv3 = false;
        try
        {
            auto realms = api.GetRealms(nullptr);
            {
                std::lock_guard lock(_mutex);
                if (generation != _discoveryGeneration)
                {
                    return;
                }
            }

            mainId = RealmId(FindMain(realms));
            const auto* ppv3 = FindPPv3(realms);
            publicPPv3 = ppv3 != nullptr;
            if (!publicPPv3)
            {
                realms = api.GetRealms(&session.value());
                ppv3 = FindPPv3(realms);
            }
            if (ppv3 && ppv3->IsAcceptingScores)
            {
                ppv3Id = RealmId(ppv3);
            }
        }
        catch (const Core::Api::Generated::ApiException& ex)
        {
            if (ex.statusCode == 401)
            {
                EventDispatch revokeDispatch;
                {
                    std::lock_guard lock(_mutex);
                    if (generation != _discoveryGeneration)
                    {
                        return;
                    }
                    _mainId = mainId;
                    ++_discoveryGeneration;
                    bool signedOut = _session.has_value();
                    _session.reset();
                    revokeDispatch = SetAccessLocked(std::nullopt, false, signedOut, true);
                }
                Dispatch(revokeDispatch);
                return;
            }
            WARN("Could not load ScoreSaber realms: {:s}", ex.what());
        }
        catch (const std::exception& ex)
        {
            WARN("Could not load ScoreSaber realms: {:s}", ex.what());
        }

        EventDispatch accessDispatch;
        {
            std::lock_guard lock(_mutex);
            if (generation != _discoveryGeneration)
            {
                return;
            }
            _mainId = mainId;
            accessDispatch = SetAccessLocked(ppv3Id, publicPPv3, false, notifySelectionChange);
        }
        Dispatch(accessDispatch);
    }

    void RealmSelection::RefreshAsync(std::optional<Data::GameSession> session, bool notifySelectionChange)
    {
        SafePtr<RealmSelection> self(this);
        Utils::Async::Run([self, session = std::move(session), notifySelectionChange]() {
            if (!self)
            {
                return;
            }
            Core::Api::ScoreSaberApiClient apiClient;
            self->RefreshSync(apiClient, session, notifySelectionChange);
        });
    }

    void RealmSelection::Select(bool ppv3)
    {
        bool needsSave = false;
        EventDispatch dispatch;
        {
            std::lock_guard lock(_mutex);
            if (!_session.has_value() || (ppv3 && !_ppv3Id.has_value()))
            {
                return;
            }

            auto& chosen = ppv3 ? Data::Private::Settings::ppv3Players : Data::Private::Settings::mainRealmPlayers;
            auto& other = ppv3 ? Data::Private::Settings::mainRealmPlayers : Data::Private::Settings::ppv3Players;
            if (chosen.insert(_session->playerId).second)
            {
                other.erase(_session->playerId);
                needsSave = true;
            }
            dispatch = SetAccessLocked(_ppv3Id, _publicPPv3, false, true);
        }

        if (needsSave && _settings)
        {
            _settings->Save();
        }
        Dispatch(dispatch);
    }

    void RealmSelection::Revoke(bool sessionExpired)
    {
        EventDispatch dispatch;
        {
            std::lock_guard lock(_mutex);
            ++_discoveryGeneration;
            bool signedOut = sessionExpired && _session.has_value();
            if (signedOut)
            {
                _session.reset();
            }
            dispatch = SetAccessLocked(std::nullopt, false, signedOut, true);
        }
        Dispatch(dispatch);
    }

    RealmSelection::EventDispatch RealmSelection::SetAccessLocked(std::optional<int> ppv3Id, bool publicPPv3, bool playerChanged, bool notifySelectionChange)
    {
        bool accessChanged = _ppv3Id != ppv3Id;
        bool wasPPv3 = _ppv3Id.has_value() && _id == _ppv3Id;
        bool visibilityChanged = wasPPv3 && _publicPPv3 != publicPPv3;
        _ppv3Id = ppv3Id;
        _publicPPv3 = publicPPv3;

        bool usePPv3 = _ppv3Id.has_value() && _session.has_value() &&
            Data::Private::Settings::mainRealmPlayers.find(_session->playerId) == Data::Private::Settings::mainRealmPlayers.end() &&
            (publicPPv3 || Data::Private::Settings::ppv3Players.find(_session->playerId) != Data::Private::Settings::ppv3Players.end());
        std::optional<int> selected = usePPv3 ? ppv3Id : _mainId;

        if (_id != selected || playerChanged || visibilityChanged)
        {
            _id = selected;
            _revision++;
            if (notifySelectionChange)
            {
                return {true, false};
            }
            return {false, true};
        }
        if (accessChanged)
        {
            return {false, true};
        }
        return {false, false};
    }

    void RealmSelection::Dispatch(EventDispatch dispatch)
    {
        if (!dispatch.changed && !dispatch.accessChanged)
        {
            return;
        }
        SafePtr<RealmSelection> self(this);
        Utils::Async::Main([self, dispatch]() {
            if (!self)
            {
                return;
            }
            if (dispatch.changed)
            {
                self->Changed.Invoke();
            }
            if (dispatch.accessChanged)
            {
                self->AccessChanged.Invoke();
            }
        });
    }
}
