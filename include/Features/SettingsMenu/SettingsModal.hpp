#pragma once
#include <beatsaber-hook/shared/stringw.hpp>
#include <System/Object.hpp>

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"
#include "Features/Live/Ludus/Services/LudusSessionService.hpp"
#include "Features/Players/Services/DevicePairingService.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ModalView.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <HMUI/TextSegmentedControl.hpp>
#include <System/Collections/Generic/List_1.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Transform.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::SettingsMenu, SettingsModal, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Live::Ludus::Services::LudusSessionService*, _ludusSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Leaderboards::Services::LeaderboardScreenSession*, _leaderboardSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Players::Services::LocalPlayerPanelSession*, _localPlayerPanelSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Players::Services::GameSessionService*, _gameSessionService);

    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ModalView*, _modal);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TextSegmentedControl*, _personalBestModeSegments);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _personalBestModeDescription);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _accountSignedInCard);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _accountSignedOutCard);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _accountPlayerName);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _accountPlayerMeta);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _signOutButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _cancelSignOutButton);

    DECLARE_INSTANCE_METHOD(void, Close);
    DECLARE_INSTANCE_METHOD(void, PersonalBestModeSelected, HMUI::SegmentedControl* control, int index);
    DECLARE_INSTANCE_METHOD(void, ClickedSignIn);
    DECLARE_INSTANCE_METHOD(void, ClickedSignOut);
    DECLARE_INSTANCE_METHOD(void, ClickedCancelSignOut);

    DECLARE_INSTANCE_METHOD(bool, get_showLocalPlayerRank);
    DECLARE_INSTANCE_METHOD(void, set_showLocalPlayerRank, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_hideNAScores);
    DECLARE_INSTANCE_METHOD(void, set_hideNAScores, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_enableCountryLeaderboards);
    DECLARE_INSTANCE_METHOD(void, set_enableCountryLeaderboards, bool value);
    DECLARE_INSTANCE_METHOD(StringW, get_locationFilterMode);
    DECLARE_INSTANCE_METHOD(void, set_locationFilterMode, StringW value);
    DECLARE_INSTANCE_METHOD(System::Collections::Generic::List_1<Il2CppObject*>*, get_locationFilterOptions);

    DECLARE_INSTANCE_METHOD(bool, get_showFlags);
    DECLARE_INSTANCE_METHOD(void, set_showFlags, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showAvatars);
    DECLARE_INSTANCE_METHOD(void, set_showAvatars, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showDevices);
    DECLARE_INSTANCE_METHOD(void, set_showDevices, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showScore);
    DECLARE_INSTANCE_METHOD(void, set_showScore, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showAccuracy);
    DECLARE_INSTANCE_METHOD(void, set_showAccuracy, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showPP);
    DECLARE_INSTANCE_METHOD(void, set_showPP, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showCombo);
    DECLARE_INSTANCE_METHOD(void, set_showCombo, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showModifiers);
    DECLARE_INSTANCE_METHOD(void, set_showModifiers, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showScoreAge);
    DECLARE_INSTANCE_METHOD(void, set_showScoreAge, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showStatusChip);
    DECLARE_INSTANCE_METHOD(void, set_showStatusChip, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showProfileRanks);
    DECLARE_INSTANCE_METHOD(void, set_showProfileRanks, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_showProfileDevices);
    DECLARE_INSTANCE_METHOD(void, set_showProfileDevices, bool value);

    DECLARE_INSTANCE_METHOD(bool, get_publicLivePresenceEnabled);
    DECLARE_INSTANCE_METHOD(void, set_publicLivePresenceEnabled, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_liveChatOverlayEnabled);
    DECLARE_INSTANCE_METHOD(void, set_liveChatOverlayEnabled, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_liveChatOverlayAlwaysShow);
    DECLARE_INSTANCE_METHOD(void, set_liveChatOverlayAlwaysShow, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_liveChatOverlayGameplayEnabled);
    DECLARE_INSTANCE_METHOD(void, set_liveChatOverlayGameplayEnabled, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_shareHsvProfiles);
    DECLARE_INSTANCE_METHOD(void, set_shareHsvProfiles, bool value);
    DECLARE_INSTANCE_METHOD(float, get_liveChatOverlayScale);
    DECLARE_INSTANCE_METHOD(void, set_liveChatOverlayScale, float value);
    DECLARE_INSTANCE_METHOD(float, get_liveChatOverlayTextScale);
    DECLARE_INSTANCE_METHOD(void, set_liveChatOverlayTextScale, float value);

    DECLARE_INSTANCE_METHOD(bool, get_saveLocalReplays);
    DECLARE_INSTANCE_METHOD(void, set_saveLocalReplays, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_replayOverrideHandedness);
    DECLARE_INSTANCE_METHOD(void, set_replayOverrideHandedness, bool value);
    DECLARE_INSTANCE_METHOD(bool, get_useRecordedPlayerSettings);
    DECLARE_INSTANCE_METHOD(void, set_useRecordedPlayerSettings, bool value);

    DECLARE_CTOR(ctor,
                 Core::Configuration::SettingsService* settings,
                 Features::Live::Ludus::Services::LudusSessionService* ludusSession,
                 Features::Leaderboards::Services::LeaderboardScreenSession* leaderboardSession,
                 Features::Players::Services::LocalPlayerPanelSession* localPlayerPanelSession,
                 Features::Players::Services::GameSessionService* gameSessionService);

  public:
    Utils::Event<> SignInRequested;
    Utils::Event<> Closed;

    void Show(UnityEngine::Transform* parent);
    void Hide(bool animated = false);
    void RefreshAccountTab();

  private:
    Data::Private::PersonalBestRowMode ResolvePersonalBestMode() const;
    void SyncPersonalBestModeSelection();
    void UpdatePersonalBestModeDescription();

    std::shared_ptr<BSML::BSMLParser> _parser;
    bool _confirmingSignOut = false;
};
