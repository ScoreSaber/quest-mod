#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/Domain/LeaderboardDetails.hpp"
#include "Features/Leaderboards/Domain/LeaderboardScreenState.hpp"
#include "Features/Leaderboards/Domain/ScoreMap.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/LeaderboardMenu.hpp"
#include "Features/Leaderboards/UI/LeaderboardScoreRowView.hpp"
#include "Features/Leaderboards/UI/PanelView.hpp"
#include "Features/Leaderboards/UI/PlayerPlaysFilterModal.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreDetailView.hpp"
#include "Features/Live/Cancellation.hpp"
#include "Features/Live/Compete/Services/CompeteDirectoryService.hpp"
#include "Features/Live/Ludus/Services/LudusSessionService.hpp"
#include "Features/LocalPlays/Services/LocalPlayStore.hpp"
#include "Features/MainMenu/ScoreSaberMenuNavigator.hpp"
#include "Features/Players/Profile/ProfileDetailView.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Features/Players/UI/QuestPairingModal.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "Features/Realms/RealmSwitcher.hpp"
#include "Features/SettingsMenu/SettingsModal.hpp"

#include <GlobalNamespace/PlatformLeaderboardViewController.hpp>
#include <GlobalNamespace/PlatformLeaderboardsModel.hpp>
#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/IconSegmentedControl.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <HMUI/TableView.hpp>
#include <HMUI/Touchable.hpp>
#include <UnityEngine/Behaviour.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UI/Button.hpp>
#include <bsml/shared/BSML/Components/CustomCellListTableData.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, ScoreSaberLeaderboardPanel, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _contentRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::GameObject*, _boardHost);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _upButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _downButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::IconSegmentedControl*, _scopeSegmentedControl);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statusChipRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statusChipBadge);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statusChipLabel);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statusStarsRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statusStarsText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _statusChipSegmentFill);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Realms::RealmSwitcher*, _realmSwitcher);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _scoresRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::CustomCellListTableData*, _leaderboardList);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _loadingRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _errorState);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _errorTitle);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _errorText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _personalBestSeparator);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _personalBestRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _myPlaysEntryRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _myPlaysControlsRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _sortAccuracyButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _sortTimeButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _filterPlaysButton);

    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::PlatformLeaderboardViewController*, _platformVC);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardDeviceIconService*, _deviceIcons);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::LocalPlayerPanelSession*, _localPlayerPanelSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Features::Realms::RealmSelection*, _realms);
    DECLARE_INSTANCE_FIELD_PRIVATE(Live::Compete::Services::CompeteDirectoryService*, _competeDirectoryService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Live::Ludus::Services::LudusSessionService*, _ludusSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(MainMenu::ScoreSaberMenuNavigator*, _menuNavigator);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardMenu*, _leaderboardMenu);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreDetails::ScoreDetailView*, _scoreDetailView);
    DECLARE_INSTANCE_FIELD_PRIVATE(SettingsMenu::SettingsModal*, _settingsModal);
    DECLARE_INSTANCE_FIELD_PRIVATE(PlayerPlaysFilterModal*, _playerPlaysFilterModal);
    DECLARE_INSTANCE_FIELD_PRIVATE(LocalPlays::Services::LocalPlayStore*, _localPlayStore);
    DECLARE_INSTANCE_FIELD_PRIVATE(PanelView*, _panelView);
    DECLARE_INSTANCE_FIELD_PRIVATE(RecycledRowTableSource*, _tableDataSource);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TableView*, _tableView);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardScoreRowView*, _personalBestView);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Profile::ProfileDetailView*, _profileModal);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::UI::QuestPairingModal*, _pairingModal);

    DECLARE_INSTANCE_METHOD(void, UpClicked);
    DECLARE_INSTANCE_METHOD(void, DownClicked);
    DECLARE_INSTANCE_METHOD(void, MyPlaysClicked);
    DECLARE_INSTANCE_METHOD(void, SortAccuracyClicked);
    DECLARE_INSTANCE_METHOD(void, SortTimeClicked);
    DECLARE_INSTANCE_METHOD(void, FilterPlaysClicked);
    DECLARE_INSTANCE_METHOD(void, ScopeSelected, HMUI::SegmentedControl* control, int index);
    DECLARE_INSTANCE_METHOD(void, OnDisable);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    enum class Scope { Global, AroundPlayer, Friends, Country };

    static ScoreSaberLeaderboardPanel* Attach(GlobalNamespace::PlatformLeaderboardViewController* platformVC);

    void ShowForSupportedMap();
    void HideForUnsupportedMap();
    void SyncPlatformControls();
    void HideModals();
    void ApplyState(const Data::LeaderboardScreenState& state);
    void ApplyPlayerPanelState(const Data::LocalPlayerPanelState& state, bool showSignIn = false, bool showRetry = false, std::string_view retryMessage = "");
    void SetUploadState(bool uploading, bool success, const std::string& errorMessage);
    void AllowReplayWatching(bool allow);
    void OpenPairingModal();
    bool IsShowingForSupportedMap() const { return _showingForSupportedMap; }

  private:
    void Initialize();
    void InitializeStatusChip();
    void SelectScope(Scope scope);
    void SelectScopeIcon();
    void UpdateLocationScopeHint();
    std::string LocationScopeHint() const;
    bool ShouldShowPersonalBestRow(const Data::LeaderboardScreenState& state, bool scoresActive, bool myPlaysEntryActive, bool myPlaysControlsActive) const;
    bool IsLocalPlayerInCurrentScores(const Data::LeaderboardScreenState& state, bool scoresActive) const;
    void HidePlatformControls();
    void ShiftExternalHeaderControls();
    void RestorePlatformControls();
    void DisableNavigationBackdropRaycasts();
    void OpenScoreDetails(const Data::ScoreMap& scoreMap);
    void OpenPlayerProfile(const std::string& playerId);
    void WatchReplay(const Data::ScoreMap& scoreMap);
    void InitializeRow(LeaderboardScoreRowView* row);
    void UpdatePlayerPlaysControls(const Data::PlayerPlaysViewOptions& options);
    bool HasAuthenticatedGameSession() const;
    void RefreshTournamentActionVisibility();
    void CancelTournamentActionRefresh();
    std::string FormatStatusChip(const Data::LeaderboardScreenState& state) const;
    static std::string FormatErrorTitle(const Data::LeaderboardScreenState& state);

    struct ShiftedRect
    {
        SafePtrUnity<UnityEngine::RectTransform> rect;
        UnityEngine::Vector2 originalPosition;
    };

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::vector<SafePtrUnity<UnityEngine::GameObject>> _hiddenPlatformObjects;
    std::vector<SafePtrUnity<UnityEngine::Behaviour>> _disabledPlatformBehaviours;
    std::vector<SafePtrUnity<HMUI::Touchable>> _disabledNavTouchables;
    std::vector<ShiftedRect> _shiftedHeaderRects;
    std::vector<Data::ScoreMap> _items;
    Data::LeaderboardScreenState _state;
    std::optional<Data::LeaderboardStatus> _shownStatus;
    std::optional<Data::PlayerPlaysViewOptions> _shownPlayerPlaysOptions;
    Data::LeaderboardScreenStatus _shownScreenStatus = Data::LeaderboardScreenStatus::Loading;
    Scope _scope = Scope::Global;
    float _revealFrom = -1.0f;
    bool _ranked = false;
    bool _hasShownStatus = false;
    bool _showingForSupportedMap = false;
    bool _allowReplayWatching = true;
    bool _replayDownloading = false;
    bool _hasActiveTournaments = false;
    std::shared_ptr<Live::CancellationSource> _tournamentRefreshCts;
    uint64_t _loginStatusToken = 0;
    uint64_t _realmChangedToken = 0;
    uint64_t _menuToken = 0;
    uint64_t _panelProfileToken = 0;
    uint64_t _panelGlobalRankToken = 0;
    uint64_t _panelCountryRankToken = 0;
    uint64_t _panelSignInToken = 0;
    uint64_t _panelRetryToken = 0;
    uint64_t _menuProfileToken = 0;
    uint64_t _menuRankingsToken = 0;
    uint64_t _menuCompeteToken = 0;
    uint64_t _menuSettingsToken = 0;
    uint64_t _menuAboutToken = 0;
    uint64_t _scoreDetailProfileToken = 0;
    uint64_t _profileScoresToken = 0;
    uint64_t _settingsSignInToken = 0;
};
