#pragma once
#include <beatsaber-hook/shared/stringw.hpp>

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreDetailView.hpp"
#include "Features/Live/Cancellation.hpp"
#include "Features/Players/Domain/Player.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"
#include "Features/Players/Profile/ProfileDetailView.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/PlayerPlaysService.hpp"
#include "Utils/Event.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ModalView.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <HMUI/TableView.hpp>
#include <HMUI/TextSegmentedControl.hpp>
#include <HMUI/ViewController.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UI/Button.hpp>
#include <bsml/shared/BSML/Components/CustomCellListTableData.hpp>
#include <bsml/shared/BSML/Components/Keyboard/ModalKeyboard.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile, PlayerScoresViewController, HMUI::ViewController) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::PlayerPlaysService*, _playsService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(Leaderboards::UI::LeaderboardDeviceIconService*, _deviceIcons);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);

    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _avatarImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _flagImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _prefixImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _nameText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _ppPill);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _ppText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _rankSummaryText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TextSegmentedControl*, _filterSegments);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _searchButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _clearSearchButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _noticeText);

    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::CustomCellListTableData*, _playsList);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _previousPageButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _nextPageButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _listContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _loadingContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _messageContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _messageText);

    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ModalKeyboard*, _searchKeyboard);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ModalView*, _downloadModal);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _downloadCoverImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _downloadTitleText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _downloadSubtitleText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _downloadPromptText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::GameObject*, _downloadSpinner);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _downloadStatusText);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _confirmDownloadButton);

    DECLARE_INSTANCE_FIELD_PRIVATE(Leaderboards::UI::RecycledRowTableSource*, _tableSource);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TableView*, _tableView);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Profile::ProfileDetailView*, _profileDetailView);
    DECLARE_INSTANCE_FIELD_PRIVATE(Leaderboards::UI::ScoreDetails::ScoreDetailView*, _scoreDetailView);

    DECLARE_INJECT_METHOD(void, Construct,
                          Players::Services::PlayerPlaysService* playsService,
                          Players::Services::GameSessionService* gameSessionService,
                          Core::Presentation::RemoteImageService* remoteImageService,
                          Core::Presentation::ScoreSaberUIMaterials* materials,
                          Leaderboards::UI::LeaderboardDeviceIconService* deviceIcons,
                          Core::Presentation::UIAnimator* animator);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidDeactivate, &HMUI::ViewController::DidDeactivate, bool removedFromHierarchy, bool screenSystemDisabling);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);

    DECLARE_INSTANCE_METHOD(void, FilterSelected, HMUI::SegmentedControl* control, int index);
    DECLARE_INSTANCE_METHOD(StringW, get_searchQuery);
    DECLARE_INSTANCE_METHOD(void, set_searchQuery, StringW value);
    DECLARE_INSTANCE_METHOD(void, OpenSearch);
    DECLARE_INSTANCE_METHOD(void, SearchEntered, StringW value);
    DECLARE_INSTANCE_METHOD(void, ClearSearch);
    DECLARE_INSTANCE_METHOD(void, OpenRankings);
    DECLARE_INSTANCE_METHOD(void, ConfirmDownload);
    DECLARE_INSTANCE_METHOD(void, CancelDownloadClicked);
    DECLARE_INSTANCE_METHOD(void, PreviousPage);
    DECLARE_INSTANCE_METHOD(void, NextPage);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<GlobalNamespace::BeatmapLevel*, GlobalNamespace::BeatmapKey> MapSelected;
    Utils::Event<> RankingsSelected;
    Utils::Event<const std::string&> PlayerScoresSelected;

    void Prepare(const std::string& playerId, Data::PlayerPlaysTab initialTab);
    void RealmChanged();
    void ApplyProfile(const std::optional<Data::Player>& profile);

  private:
    enum class ListStatus { Loading, Loaded, Empty, Error };

    bool IsLocalTarget() const;
    void SelectTab(Data::PlayerPlaysTab tab);
    void ApplyTab();
    void ApplyHeaderProfile();
    void ApplySearch(std::string value);
    void UpdateSearchUi();
    void SetNotice(std::string_view notice);
    void SetStatus(ListStatus status);
    bool CanMove(int delta) const;
    void MovePage(int delta);
    void Refresh(UnityEngine::Vector2 revealFrom);
    void OnNameClicked();
    void ShowProfileFromScore(const std::string& playerId);
    void OpenProfileModal(const std::string& playerId);
    void OnProfileScoresSelected(const std::string& playerId);
    void ShowScore(const Data::PlayerPlay& play);
    void WatchReplayFromModal(const Data::PlayerPlay& play);
    void OpenMap(const Data::PlayerPlay& play);
    void StartReplay(const Data::PlayerPlay& play);
    void PromptDownload(const Data::PlayerPlay& play, bool forReplay);
    void DownloadAndOpen(const Data::PlayerPlay& play, bool forReplay);
    void CancelDownload();
    void UpdateDownloadModalUi();

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _avatarBinding;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _flagBinding;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _downloadCoverBinding;
    std::vector<Data::PlayerPlay> _items;
    std::string _targetPlayerId;
    std::optional<Data::Player> _profile;
    Data::PlayerPlaysTab _tab = Data::PlayerPlaysTab::Top;
    ListStatus _status = ListStatus::Loading;
    std::string _searchQuery;
    std::optional<Data::PlayerPlay> _pendingDownloadPlay;
    bool _pendingDownloadForReplay = false;
    std::string _downloadStatus;
    bool _downloadInProgress = false;
    bool _actionInProgress = false;
    bool _pendingRefresh = false;
    int _page = 1;
    int _totalPages = 1;
    uint64_t _refreshGen = 0;
    uint64_t _actionGen = 0;
    uint64_t _profileScoresToken = 0;
    uint64_t _scoreProfileToken = 0;
    std::shared_ptr<Live::CancellationSource> _downloadCts;
};
