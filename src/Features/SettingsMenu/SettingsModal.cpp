#include "Utils/SafePtr.hpp"
#include "Features/SettingsMenu/SettingsModal.hpp"

#include "Core/Presentation/SegmentedTabs.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <System/Action.hpp>
#include <bsml/shared/BSML.hpp>
#include <custom-types/shared/delegate.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <array>

DEFINE_TYPE(ScoreSaber::Features::SettingsMenu, SettingsModal);

namespace ScoreSaber::Features::SettingsMenu
{
    using Data::Private::LeaderboardElement;
    using Data::Private::PersonalBestRowMode;
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr std::array<PersonalBestRowMode, 3> PersonalBestModes = {
            PersonalBestRowMode::Always,
            PersonalBestRowMode::HideWhenListed,
            PersonalBestRowMode::Hidden,
        };
        const std::vector<std::string> PersonalBestModeLabels = {
            "Always",
            "If unlisted",
            "Off",
        };
    }

    void SettingsModal::ctor(
        Core::Configuration::SettingsService* settings,
        Features::Live::Ludus::Services::LudusSessionService* ludusSession,
        Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession,
        Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession,
        Features::Players::Services::GameSessionService* gameSessionService)
    {
        INVOKE_CTOR();
        _settings = settings;
        _ludusSession = ludusSession;
        _leaderboardSession = leaderboardSession;
        _localPlayerPanelSession = localPlayerPanelSession;
        _gameSessionService = gameSessionService;
    }

    void SettingsModal::Show(UnityEngine::Transform* parent)
    {
        if (!_modal && parent)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::SettingsModal_bsml, parent, this);
            if (_modal)
            {
                SafePtr<SettingsModal> self(this);
                auto action = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self]() {
                    if (self) self->Close();
                }));
                _modal->add_blockerClickedEvent(action);
            }
            Core::Presentation::SegmentedTabs::Configure(_personalBestModeSegments, PersonalBestModeLabels, 2.75f, 46.0f, 5.0f);
        }
        _confirmingSignOut = false;
        SyncPersonalBestModeSelection();
        RefreshAccountTab();
        UIElements::ShowModal(_modal);
    }

    PersonalBestRowMode SettingsModal::ResolvePersonalBestMode() const
    {
        if (!_settings || !_settings->Shows(LeaderboardElement::PersonalBest))
        {
            return PersonalBestRowMode::Hidden;
        }
        return _settings->PersonalBestRowMode();
    }

    void SettingsModal::SyncPersonalBestModeSelection()
    {
        PersonalBestRowMode mode = ResolvePersonalBestMode();
        if (_personalBestModeSegments && _personalBestModeSegments->_cells)
        {
            for (int i = 0; i < static_cast<int>(PersonalBestModes.size()); ++i)
            {
                if (PersonalBestModes[i] == mode && i < _personalBestModeSegments->_cells->get_Count())
                {
                    _personalBestModeSegments->SelectCellWithNumber(i);
                    break;
                }
            }
        }
        UpdatePersonalBestModeDescription();
    }

    void SettingsModal::UpdatePersonalBestModeDescription()
    {
        if (!_personalBestModeDescription) return;
        std::string_view desc = "Always show your score row at the bottom";
        switch (ResolvePersonalBestMode())
        {
            case PersonalBestRowMode::HideWhenListed:
                desc = "Hide when your score is already on this page";
                break;
            case PersonalBestRowMode::Hidden:
                desc = "Never show your score row at the bottom";
                break;
            default:
                break;
        }
        _personalBestModeDescription->set_text(StringW(desc));
    }

    void SettingsModal::PersonalBestModeSelected(HMUI::SegmentedControl*, int index)
    {
        if (index < 0 || index >= static_cast<int>(PersonalBestModes.size()) || !_settings)
        {
            return;
        }
        PersonalBestRowMode mode = PersonalBestModes[index];
        _settings->SetPersonalBestRowMode(mode);
        _settings->SetShown(LeaderboardElement::PersonalBest, mode != PersonalBestRowMode::Hidden);
        UpdatePersonalBestModeDescription();
    }

    void SettingsModal::Hide(bool animated)
    {
        if (!_modal) return;
        if (animated)
        {
            _modal->Hide(true, nullptr);
        }
        else
        {
            UIElements::HideModalImmediate(_modal);
        }
    }

    void SettingsModal::Close()
    {
        if (_modal) _modal->Hide(true, nullptr);
        if (_settings) _settings->Save();
        if (_leaderboardSession) _leaderboardSession->RefreshFromFirstPage();
        if (_localPlayerPanelSession) _localPlayerPanelSession->ApplyCurrentSettings();
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::RefreshLeaderboard();
        Closed.Invoke();
    }

    void SettingsModal::RefreshAccountTab()
    {
        bool signedIn = _gameSessionService && _gameSessionService->HasAuthenticatedSession();
        if (_accountSignedInCard) _accountSignedInCard->get_gameObject()->SetActive(signedIn);
        if (_accountSignedOutCard) _accountSignedOutCard->get_gameObject()->SetActive(!signedIn);

        if (signedIn)
        {
            auto panelState = _localPlayerPanelSession ? _localPlayerPanelSession->CurrentState() : Data::LocalPlayerPanelState::Initial();
            if (panelState.player.has_value())
            {
                const auto& player = *panelState.player;
                if (_accountPlayerName) _accountPlayerName->set_text(StringW(Paper::StringConvert::from_utf16(player.name)));
                if (_accountPlayerMeta)
                {
                    _accountPlayerMeta->set_text(StringW(fmt::format("Global #{}  \xC2\xB7  {}",
                        LeaderboardFormatting::Number(player.rank), LeaderboardFormatting::PP(player.pp))));
                }
            }
            else if (auto info = _gameSessionService->GetLocalPlayerInfo())
            {
                if (_accountPlayerName) _accountPlayerName->set_text(StringW(info->playerName));
                if (_accountPlayerMeta) _accountPlayerMeta->set_text(StringW("ID " + info->playerId));
            }

            if (_signOutButton) _signOutButton->ApplyText(_confirmingSignOut ? "Confirm Sign Out" : "Sign Out");
            if (_cancelSignOutButton) _cancelSignOutButton->get_gameObject()->SetActive(_confirmingSignOut);
        }
    }

    void SettingsModal::ClickedSignIn()
    {
        Hide(false);
        SignInRequested.Invoke();
    }

    void SettingsModal::ClickedSignOut()
    {
        if (!_confirmingSignOut)
        {
            _confirmingSignOut = true;
            RefreshAccountTab();
            return;
        }
        _confirmingSignOut = false;
        Features::Players::Services::DevicePairing::SignOut();
        RefreshAccountTab();
    }

    void SettingsModal::ClickedCancelSignOut()
    {
        _confirmingSignOut = false;
        RefreshAccountTab();
    }

    bool SettingsModal::get_showLocalPlayerRank() { return _settings->ShowLocalPlayerRank(); }
    void SettingsModal::set_showLocalPlayerRank(bool v) { _settings->SetShowLocalPlayerRank(v); }
    bool SettingsModal::get_hideNAScores() { return _settings->HideNAScoresFromLeaderboard(); }
    void SettingsModal::set_hideNAScores(bool v) { _settings->SetHideNAScoresFromLeaderboard(v); }
    bool SettingsModal::get_enableCountryLeaderboards() { return _settings->EnableCountryLeaderboards(); }
    void SettingsModal::set_enableCountryLeaderboards(bool v) { _settings->SetEnableCountryLeaderboards(v); }
    StringW SettingsModal::get_locationFilterMode() { return StringW(_settings->LocationFilterMode()); }
    void SettingsModal::set_locationFilterMode(StringW v) { _settings->SetLocationFilterMode(v ? static_cast<std::string>(v) : "Country"); }

    System::Collections::Generic::List_1<Il2CppObject*>* SettingsModal::get_locationFilterOptions()
    {
        auto* list = System::Collections::Generic::List_1<Il2CppObject*>::New_ctor();
        list->Add(reinterpret_cast<Il2CppObject*>(static_cast<System::String*>(StringW("Country"))));
        list->Add(reinterpret_cast<Il2CppObject*>(static_cast<System::String*>(StringW("Region"))));
        return list;
    }

    bool SettingsModal::get_showFlags() { return _settings->Shows(LeaderboardElement::Flags); }
    void SettingsModal::set_showFlags(bool v) { _settings->SetShown(LeaderboardElement::Flags, v); }
    bool SettingsModal::get_showAvatars() { return _settings->Shows(LeaderboardElement::Avatars); }
    void SettingsModal::set_showAvatars(bool v) { _settings->SetShown(LeaderboardElement::Avatars, v); }
    bool SettingsModal::get_showDevices() { return _settings->Shows(LeaderboardElement::Devices); }
    void SettingsModal::set_showDevices(bool v) { _settings->SetShown(LeaderboardElement::Devices, v); }
    bool SettingsModal::get_showScore() { return _settings->Shows(LeaderboardElement::Score); }
    void SettingsModal::set_showScore(bool v) { _settings->SetShown(LeaderboardElement::Score, v); }
    bool SettingsModal::get_showAccuracy() { return _settings->Shows(LeaderboardElement::Accuracy); }
    void SettingsModal::set_showAccuracy(bool v) { _settings->SetShown(LeaderboardElement::Accuracy, v); }
    bool SettingsModal::get_showPP() { return _settings->Shows(LeaderboardElement::PP); }
    void SettingsModal::set_showPP(bool v) { _settings->SetShown(LeaderboardElement::PP, v); }
    bool SettingsModal::get_showCombo() { return _settings->Shows(LeaderboardElement::Combo); }
    void SettingsModal::set_showCombo(bool v) { _settings->SetShown(LeaderboardElement::Combo, v); }
    bool SettingsModal::get_showModifiers() { return _settings->Shows(LeaderboardElement::Modifiers); }
    void SettingsModal::set_showModifiers(bool v) { _settings->SetShown(LeaderboardElement::Modifiers, v); }
    bool SettingsModal::get_showScoreAge() { return _settings->Shows(LeaderboardElement::ScoreAge); }
    void SettingsModal::set_showScoreAge(bool v) { _settings->SetShown(LeaderboardElement::ScoreAge, v); }
    bool SettingsModal::get_showStatusChip() { return _settings->Shows(LeaderboardElement::StatusChip); }
    void SettingsModal::set_showStatusChip(bool v) { _settings->SetShown(LeaderboardElement::StatusChip, v); }
    bool SettingsModal::get_showProfileRanks() { return _settings->Shows(LeaderboardElement::ProfileRanks); }
    void SettingsModal::set_showProfileRanks(bool v) { _settings->SetShown(LeaderboardElement::ProfileRanks, v); }
    bool SettingsModal::get_showProfileDevices() { return _settings->Shows(LeaderboardElement::ProfileDevices); }
    void SettingsModal::set_showProfileDevices(bool v) { _settings->SetShown(LeaderboardElement::ProfileDevices, v); }

    bool SettingsModal::get_publicLivePresenceEnabled() { return !_settings->PublicLivePresenceOptOut(); }
    void SettingsModal::set_publicLivePresenceEnabled(bool v)
    {
        bool optOut = !v;
        if (_settings->PublicLivePresenceOptOut() == optOut) return;
        _settings->SetPublicLivePresenceOptOut(optOut);
        if (_ludusSession) _ludusSession->ApplyPublicLivePresencePreference();
    }

    bool SettingsModal::get_liveChatOverlayEnabled() { return _settings->LiveChatOverlayEnabled(); }
    void SettingsModal::set_liveChatOverlayEnabled(bool v) { _settings->SetLiveChatOverlayEnabled(v); }
    bool SettingsModal::get_liveChatOverlayAlwaysShow() { return _settings->LiveChatOverlayAlwaysShow(); }
    void SettingsModal::set_liveChatOverlayAlwaysShow(bool v) { _settings->SetLiveChatOverlayAlwaysShow(v); }
    bool SettingsModal::get_liveChatOverlayGameplayEnabled() { return _settings->LiveChatOverlayGameplayEnabled(); }
    void SettingsModal::set_liveChatOverlayGameplayEnabled(bool v) { _settings->SetLiveChatOverlayGameplayEnabled(v); }
    bool SettingsModal::get_shareHsvProfiles() { return _settings->ShareHsvProfiles(); }
    void SettingsModal::set_shareHsvProfiles(bool v) { _settings->SetShareHsvProfiles(v); }
    float SettingsModal::get_liveChatOverlayScale() { return _settings->LiveChatOverlayScale(); }
    void SettingsModal::set_liveChatOverlayScale(float v) { _settings->SetLiveChatOverlayScale(std::clamp(v, 0.85f, 1.75f)); }
    float SettingsModal::get_liveChatOverlayTextScale() { return _settings->LiveChatOverlayTextScale(); }
    void SettingsModal::set_liveChatOverlayTextScale(float v) { _settings->SetLiveChatOverlayTextScale(std::clamp(v, 0.9f, 1.8f)); }

    bool SettingsModal::get_saveLocalReplays() { return _settings->SaveLocalReplays(); }
    void SettingsModal::set_saveLocalReplays(bool v) { _settings->SetSaveLocalReplays(v); }
    bool SettingsModal::get_replayOverrideHandedness() { return _settings->ReplayOverrideHandedness(); }
    void SettingsModal::set_replayOverrideHandedness(bool v) { _settings->SetReplayOverrideHandedness(v); }
    bool SettingsModal::get_useRecordedPlayerSettings() { return _settings->UseRecordedPlayerSettings(); }
    void SettingsModal::set_useRecordedPlayerSettings(bool v) { _settings->SetUseRecordedPlayerSettings(v); }
}
