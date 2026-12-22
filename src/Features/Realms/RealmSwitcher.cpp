#include "Features/Realms/RealmSwitcher.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/SafePtr.hpp"
#include "assets.hpp"

#include <bsml/shared/BSML.hpp>
#include <bsml/shared/Helpers/getters.hpp>

DEFINE_TYPE(ScoreSaber::Features::Realms, RealmSwitcher);

namespace ScoreSaber::Features::Realms
{
    namespace LeaderboardStyle = ScoreSaber::Features::Leaderboards::UI::LeaderboardStyle;
    namespace UIElements = ScoreSaber::Features::Leaderboards::UI::UIElements;

    void RealmSwitcher::ctor()
    {
        INVOKE_CTOR();
    }

    void RealmSwitcher::Parse()
    {
        if (!_parser)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::RealmSwitcher_bsml, transform, this);
        }

        if (!_realms)
        {
            if (auto* container = BSML::Helpers::GetDiContainer())
            {
                _realms = container->TryResolve<RealmSelection*>();
                _sessions = container->TryResolve<Players::Services::GameSessionService*>();
            }
            if (!_realms)
            {
                auto currentRealms = RealmSelection::Current();
                _realms = currentRealms ? currentRealms.ptr() : nullptr;
            }
            if (_realms)
            {
                SafePtrUnity<RealmSwitcher> self(this);
                _changedToken = _realms->Changed.Add([self]() {
                    if (self) self->Render();
                });
                _accessChangedToken = _realms->AccessChanged.Add([self]() {
                    if (self) self->Render();
                });
            }
        }

        Render();
    }

    void RealmSwitcher::Render()
    {
        bool isPPv3 = _realms && _realms->IsPPv3();
        bool unlocked = _realms && _realms->CanViewPPv3();

        if (trigger)
        {
            auto color = isPPv3 ? LeaderboardStyle::PP : LeaderboardStyle::Muted;
            trigger->set_defaultColor(color);
            trigger->set_color(color);
        }
        if (main)
        {
            if (main->Icon) main->Icon->get_gameObject()->SetActive(!isPPv3);
            if (main->Background)
            {
                auto color = isPPv3 ? LeaderboardStyle::Control : LeaderboardStyle::Primary;
                main->Background->set_defaultColor(color);
                main->Background->set_color(color);
            }
        }
        if (ppv3)
        {
            if (ppv3->Icon) ppv3->Icon->get_gameObject()->SetActive(isPPv3);
            if (ppv3->Background)
            {
                auto color = isPPv3 ? LeaderboardStyle::Primary : LeaderboardStyle::Control;
                ppv3->Background->set_defaultColor(color);
                ppv3->Background->set_color(color);
                ppv3->Background->set_raycastTarget(unlocked);
            }
            if (ppv3->Label)
            {
                ppv3->Label->set_color(unlocked ? LeaderboardStyle::Foreground : LeaderboardStyle::Muted);
                ppv3->Label->set_text(unlocked ? "PPv3" : "PPv3  <size=75%>\xC2\xB7  Locked</size>");
            }
        }
    }

    void RealmSwitcher::open()
    {
        UIElements::ShowModal(modal);
        if (_sessions)
        {
            _sessions->RefreshRealms();
        }
    }

    void RealmSwitcher::SelectMain()
    {
        Hide(true);
        if (_realms)
        {
            _realms->Select(false);
        }
    }

    void RealmSwitcher::SelectPPv3()
    {
        Hide(true);
        if (_realms)
        {
            _realms->Select(true);
        }
    }

    void RealmSwitcher::Hide(bool animated)
    {
        if (!modal)
        {
            return;
        }
        if (animated)
        {
            modal->Hide(true, nullptr);
        }
        else
        {
            UIElements::HideModalImmediate(modal);
        }
    }

    void RealmSwitcher::OnDestroy()
    {
        if (_realms)
        {
            if (_changedToken != 0)
            {
                _realms->Changed.Remove(_changedToken);
                _changedToken = 0;
            }
            if (_accessChangedToken != 0)
            {
                _realms->AccessChanged.Remove(_accessChangedToken);
                _accessChangedToken = 0;
            }
        }
    }
}
