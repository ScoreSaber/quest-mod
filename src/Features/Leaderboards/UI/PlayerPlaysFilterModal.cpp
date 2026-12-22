#include "Features/Leaderboards/UI/PlayerPlaysFilterModal.hpp"

#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <bsml/shared/BSML.hpp>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, PlayerPlaysFilterModal);

namespace ScoreSaber::Features::Leaderboards::UI
{
    void PlayerPlaysFilterModal::ctor(Services::LeaderboardScreenSession* leaderboardSession)
    {
        INVOKE_CTOR();
        _leaderboardSession = leaderboardSession;
    }

    void PlayerPlaysFilterModal::Show(UnityEngine::Transform* parent)
    {
        if (!_modal && parent)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::PlayerPlaysFilterModal_bsml, parent, this);
        }

        SyncToggles();
        if (_modal)
        {
            UIElements::ShowModal(_modal.ptr());
        }
    }

    void PlayerPlaysFilterModal::Hide(bool animated)
    {
        if (_modal)
        {
            if (animated)
            {
                _modal->Hide(true, nullptr);
            }
            else
            {
                UIElements::HideModalImmediate(_modal.ptr());
            }
        }
    }

    void PlayerPlaysFilterModal::Close()
    {
        if (_modal)
        {
            _modal->Hide(true, nullptr);
        }
    }

    bool PlayerPlaysFilterModal::get_showClears()
    {
        return _leaderboardSession ? _leaderboardSession->PlayerPlaysOptions().filter.clears : true;
    }

    void PlayerPlaysFilterModal::set_showClears(bool value)
    {
        if (_syncing || !_leaderboardSession) return;
        UpdateFilter(_leaderboardSession->PlayerPlaysOptions().filter.With(value, std::nullopt, std::nullopt, std::nullopt));
    }

    bool PlayerPlaysFilterModal::get_showRestarts()
    {
        return _leaderboardSession ? _leaderboardSession->PlayerPlaysOptions().filter.restarts : true;
    }

    void PlayerPlaysFilterModal::set_showRestarts(bool value)
    {
        if (_syncing || !_leaderboardSession) return;
        UpdateFilter(_leaderboardSession->PlayerPlaysOptions().filter.With(std::nullopt, value, std::nullopt, std::nullopt));
    }

    bool PlayerPlaysFilterModal::get_showQuits()
    {
        return _leaderboardSession ? _leaderboardSession->PlayerPlaysOptions().filter.quits : true;
    }

    void PlayerPlaysFilterModal::set_showQuits(bool value)
    {
        if (_syncing || !_leaderboardSession) return;
        UpdateFilter(_leaderboardSession->PlayerPlaysOptions().filter.With(std::nullopt, std::nullopt, value, std::nullopt));
    }

    bool PlayerPlaysFilterModal::get_showFails()
    {
        return _leaderboardSession ? _leaderboardSession->PlayerPlaysOptions().filter.fails : true;
    }

    void PlayerPlaysFilterModal::set_showFails(bool value)
    {
        if (_syncing || !_leaderboardSession) return;
        UpdateFilter(_leaderboardSession->PlayerPlaysOptions().filter.With(std::nullopt, std::nullopt, std::nullopt, value));
    }

    void PlayerPlaysFilterModal::SyncToggles()
    {
        if (!_leaderboardSession) return;
        _syncing = true;
        auto filter = _leaderboardSession->PlayerPlaysOptions().filter;
        if (_clearsToggle) _clearsToggle->set_Value(filter.clears);
        if (_restartsToggle) _restartsToggle->set_Value(filter.restarts);
        if (_quitsToggle) _quitsToggle->set_Value(filter.quits);
        if (_failsToggle) _failsToggle->set_Value(filter.fails);
        _syncing = false;
    }

    void PlayerPlaysFilterModal::UpdateFilter(Data::PlayerPlaysFilter next)
    {
        if (FilterChanged)
        {
            FilterChanged(next);
        }
        else if (_leaderboardSession)
        {
            _leaderboardSession->SetPlayerPlaysFilter(next);
        }
    }
}
