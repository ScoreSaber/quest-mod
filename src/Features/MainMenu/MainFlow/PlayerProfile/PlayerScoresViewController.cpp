#include "Features/MainMenu/MainFlow/PlayerProfile/PlayerScoresViewController.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Presentation/PlayerPresentation.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Core/Presentation/SegmentedTabs.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/MainMenu/MainFlow/PlayerProfile/PlayRowView.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <HMUI/HoverHint.hpp>
#include <HMUI/TableViewSelectionType.hpp>
#include <TMPro/FontStyles.hpp>
#include <UnityEngine/GameObject.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <cctype>

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile, PlayerScoresViewController);

namespace ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile
{
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr Data::PlayerPlaysTab Tabs[] = {
            Data::PlayerPlaysTab::Top,
            Data::PlayerPlaysTab::Recent,
            Data::PlayerPlaysTab::All
        };
        const std::vector<std::string> TabLabels = {"Top scores", "Recent scores", "All plays"};
        const UnityEngine::Vector2 RevealFromBelow{0.0f, -1.6f};

        std::string Trim(std::string value)
        {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
            return value;
        }

        std::string TruncateWithEllipsis(std::string_view value, size_t maxLen)
        {
            if (value.size() <= maxLen) return std::string(value);
            return std::string(value.substr(0, maxLen > 1 ? maxLen - 1 : 0)) + "\xE2\x80\xA6";
        }
    }

    void PlayerScoresViewController::ctor()
    {
        INVOKE_CTOR();
    }

    void PlayerScoresViewController::Construct(
        Players::Services::PlayerPlaysService* playsService,
        Players::Services::GameSessionService* gameSessionService,
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        LeaderboardDeviceIconService* deviceIcons,
        Core::Presentation::UIAnimator* animator)
    {
        _playsService = playsService;
        _gameSessionService = gameSessionService;
        _remoteImageService = remoteImageService;
        _materials = materials;
        _deviceIcons = deviceIcons;
        _animator = animator;
    }

    StringW PlayerScoresViewController::get_searchQuery() { return StringW(_searchQuery); }
    void PlayerScoresViewController::set_searchQuery(StringW) {}

    bool PlayerScoresViewController::IsLocalTarget() const
    {
        if (_targetPlayerId.empty()) return true;
        return _gameSessionService && _targetPlayerId == _gameSessionService->GetLocalPlayerId();
    }

    void PlayerScoresViewController::Prepare(const std::string& playerId, Data::PlayerPlaysTab initialTab)
    {
        _targetPlayerId = playerId;
        _tab = initialTab;
        _profile.reset();
        _searchQuery.clear();
        _page = 1;
        _pendingRefresh = true;
        CancelDownload();
        ApplyHeaderProfile();
        UpdateSearchUi();

        if (_tableSource)
        {
            ApplyTab();
            if (get_isActivated())
            {
                _pendingRefresh = false;
                Refresh(RevealFromBelow);
            }
        }
    }

    void PlayerScoresViewController::RealmChanged()
    {
        if (_profileDetailView) _profileDetailView->Hide(false);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        ApplyProfile(std::nullopt);
        _page = 1;
        if (get_isActivated())
        {
            Refresh(RevealFromBelow);
        }
        else
        {
            _pendingRefresh = true;
        }
    }

    void PlayerScoresViewController::ApplyProfile(const std::optional<Data::Player>& profile)
    {
        _profile = profile;
        ApplyHeaderProfile();
    }

    void PlayerScoresViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool)
    {
        if (firstActivation)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::PlayerScoresViewController_bsml, get_transform(), this);

            if (_avatarImage && _remoteImageService)
            {
                auto* blank = _materials ? _materials->BlankSprite() : nullptr;
                _avatarBinding = std::make_unique<RemoteImageBinding>(_avatarImage, _remoteImageService, blank, true);
            }
            if (_flagImage && _remoteImageService)
            {
                _flagBinding = std::make_unique<RemoteImageBinding>(_flagImage, _remoteImageService);
            }
            if (_downloadCoverImage && _remoteImageService)
            {
                _downloadCoverBinding = std::make_unique<RemoteImageBinding>(_downloadCoverImage, _remoteImageService);
            }
            if (_confirmDownloadButton && _confirmDownloadButton->Background)
            {
                _confirmDownloadButton->Background->set_defaultColor(LeaderboardStyle::Primary);
                _confirmDownloadButton->Background->set_highlightColor(LeaderboardStyle::PrimaryHover);
            }

            if (_nameText)
            {
                const auto boldItalic = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic));
                const auto boldItalicUnderline = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic) | static_cast<int>(TMPro::FontStyles::Underline));
                SafePtrUnity<PlayerScoresViewController> self(this);
                auto* nameTarget = _nameText->get_gameObject()->GetComponent<PointerTarget*>();
                if (!nameTarget) nameTarget = _nameText->get_gameObject()->AddComponent<PointerTarget*>();
                nameTarget->Clicked = [self]() {
                    if (self) self->OnNameClicked();
                };
                nameTarget->Hovered = [self, boldItalic, boldItalicUnderline](bool hovered) {
                    if (self && self->_nameText)
                    {
                        self->_nameText->set_fontStyle((hovered && self->_profile.has_value()) ? boldItalicUnderline : boldItalic);
                    }
                };
            }

            _profileDetailView = Players::Profile::ProfileDetailView::Create(get_transform());
            if (_profileDetailView)
            {
                _profileScoresToken = _profileDetailView->ScoresSelected.Add([this](const std::string& playerId) {
                    OnProfileScoresSelected(playerId);
                });
            }

            _scoreDetailView = ScoreDetails::ScoreDetailView::New_ctor(_remoteImageService, _materials, _deviceIcons, _animator);
            if (_scoreDetailView)
            {
                _scoreDetailView->Attach(get_transform());
                _scoreProfileToken = _scoreDetailView->ShowProfile.Add([this](const std::string& playerId) {
                    ShowProfileFromScore(playerId);
                });
            }

            Core::Presentation::SegmentedTabs::Configure(_filterSegments, TabLabels, 3.1f, 64.0f, 5.2f);
            Core::Presentation::SegmentedTabs::AttachSearch(_filterSegments, _searchButton, _clearSearchButton);

            if (_playsList)
            {
                _tableView = _playsList->tableView;
                _tableSource = RecycledRowTableSource::Create(
                    "ScoreSaberPlayRow",
                    PlayRowView::RowHeight,
                    [this]() -> int32_t { return static_cast<int32_t>(_items.size()); },
                    [this](UnityEngine::GameObject* go) -> RecycledRowHandle {
                        auto* row = go->AddComponent<PlayRowView*>();
                        row->Initialize(
                            _remoteImageService,
                            _materials,
                            _deviceIcons,
                            [this](const Data::PlayerPlay& play) { ShowScore(play); },
                            [this](const Data::PlayerPlay& play) { OpenMap(play); },
                            _animator);
                        return {row, row->Content, [row]() { row->ClearRow(); }};
                    },
                    [this](UnityEngine::MonoBehaviour* baseRow, int32_t idx) {
                        if (idx < 0 || static_cast<size_t>(idx) >= _items.size()) return;
                        auto* row = reinterpret_cast<PlayRowView*>(baseRow);
                        row->Bind(_items[idx]);
                    });

                if (_tableView)
                {
                    _tableView->set_selectionType(HMUI::TableViewSelectionType::None);
                    _tableView->SetDataSource(reinterpret_cast<HMUI::TableView::IDataSource*>(_tableSource), true);
                }
            }

            ApplyTab();
            UpdateSearchUi();
            ApplyHeaderProfile();
        }

        UIElements::HideModalImmediate(_downloadModal);
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_profileDetailView) _profileDetailView->Hide(false);

        if (_pendingRefresh || addedToHierarchy)
        {
            _pendingRefresh = false;
            _page = 1;
            ApplyTab();
            Refresh(RevealFromBelow);
        }
        else if (!firstActivation && (_status == ListStatus::Loading || _status == ListStatus::Error))
        {
            Refresh(RevealFromBelow);
        }
    }

    void PlayerScoresViewController::DidDeactivate(bool, bool)
    {
        ++_refreshGen;
        ++_actionGen;
        _actionInProgress = false;
        CancelDownload();
        _pendingDownloadPlay.reset();
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        UIElements::HideModalImmediate(_downloadModal);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_profileDetailView) _profileDetailView->Hide(false);
    }

    void PlayerScoresViewController::OnDestroy()
    {
        ++_refreshGen;
        ++_actionGen;
        CancelDownload();
        if (_profileDetailView && _profileScoresToken != 0)
        {
            _profileDetailView->ScoresSelected.Remove(_profileScoresToken);
            _profileScoresToken = 0;
        }
        if (_scoreDetailView)
        {
            if (_scoreProfileToken != 0)
            {
                _scoreDetailView->ShowProfile.Remove(_scoreProfileToken);
                _scoreProfileToken = 0;
            }
            _scoreDetailView->Dispose();
            _scoreDetailView = nullptr;
        }
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_flagBinding) _flagBinding->Dispose();
        if (_downloadCoverBinding) _downloadCoverBinding->Dispose();
    }

    void PlayerScoresViewController::FilterSelected(HMUI::SegmentedControl*, int index)
    {
        if (index >= 0 && index < static_cast<int>(std::size(Tabs)))
        {
            SelectTab(Tabs[index]);
        }
    }

    void PlayerScoresViewController::SelectTab(Data::PlayerPlaysTab tab)
    {
        if (tab == _tab) return;
        _tab = tab;
        _page = 1;
        ApplyTab();
        Refresh(RevealFromBelow);
    }

    void PlayerScoresViewController::ApplyTab()
    {
        if (_filterSegments)
        {
            int index = -1;
            for (int i = 0; i < static_cast<int>(std::size(Tabs)); ++i)
            {
                if (Tabs[i] == _tab)
                {
                    index = i;
                    break;
                }
            }
            if (index >= 0 && _filterSegments->_cells && index < _filterSegments->_cells->get_Count())
            {
                _filterSegments->SelectCellWithNumber(index);
            }
        }
        SetNotice("");
    }

    void PlayerScoresViewController::ApplyHeaderProfile()
    {
        bool loaded = _profile.has_value();
        if (_avatarImage) _avatarImage->get_gameObject()->SetActive(loaded);
        if (_flagImage) _flagImage->get_gameObject()->SetActive(loaded);
        if (_ppPill) _ppPill->get_gameObject()->SetActive(loaded);
        if (_rankSummaryText) _rankSummaryText->get_gameObject()->SetActive(loaded);
        if (_nameText)
        {
            _nameText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            _nameText->set_raycastTarget(loaded);
        }

        if (!loaded)
        {
            if (_nameText)
            {
                _nameText->set_text(StringW(IsLocalTarget() ? "My profile" : "Player profile"));
                _nameText->set_color(LeaderboardStyle::Foreground);
            }
            if (_avatarBinding) _avatarBinding->Clear();
            if (_flagBinding) _flagBinding->Clear();
            if (_prefixImage) _prefixImage->get_gameObject()->SetActive(false);
            return;
        }

        const auto& p = *_profile;
        if (_nameText)
        {
            std::string nameUtf8 = !p.plainName.empty() ? p.plainName : Paper::StringConvert::from_utf16(p.name);
            _nameText->set_text(StringW(nameUtf8));
            _nameText->set_color(LeaderboardStyle::PlayerName(p));
        }
        if (_ppText) _ppText->set_text(StringW(LeaderboardFormatting::PPPill(p.pp)));
        if (_rankSummaryText)
        {
            std::string global = p.rank > 0 ? "#" + LeaderboardFormatting::Number(p.rank) : "Unranked";
            std::string country = p.countryRank > 0 ? fmt::format("  \xC2\xB7  #{} {}", LeaderboardFormatting::Number(p.countryRank), p.country) : "";
            _rankSummaryText->set_text(StringW(global + country));
        }
        if (_avatarBinding) _avatarBinding->Load(p.profilePicture);
        if (_flagBinding) _flagBinding->Load(Core::Api::ScoreSaberUrls::Flag(p.country));

        if (_prefixImage)
        {
            auto crown = Core::Presentation::PlayerPresentation::GetCrownDetails(p.id);
            bool hasCrown = !crown.image.empty();
            _prefixImage->get_gameObject()->SetActive(hasCrown);
            if (auto* hint = _prefixImage->GetComponent<HMUI::HoverHint*>())
            {
                hint->set_text(StringW(crown.description));
            }
            if (hasCrown) Core::Presentation::ScoreSaberAssets::SetImageResource(_prefixImage, crown.image);
            else _prefixImage->set_sprite(nullptr);
        }
    }

    void PlayerScoresViewController::OpenSearch()
    {
        UIElements::HideModalImmediate(_downloadModal);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_profileDetailView) _profileDetailView->Hide(false);
        if (_searchKeyboard)
        {
            _searchKeyboard->SetText(StringW(_searchQuery));
            UIElements::ShowModal(_searchKeyboard->modalView);
        }
    }

    void PlayerScoresViewController::SearchEntered(StringW value)
    {
        ApplySearch(value ? static_cast<std::string>(value) : "");
    }

    void PlayerScoresViewController::ClearSearch()
    {
        ApplySearch("");
    }

    void PlayerScoresViewController::ApplySearch(std::string value)
    {
        std::string normalized = Trim(std::move(value));
        if (normalized == _searchQuery) return;
        _searchQuery = std::move(normalized);
        _page = 1;
        UpdateSearchUi();
        Refresh(RevealFromBelow);
    }

    void PlayerScoresViewController::UpdateSearchUi()
    {
        bool hasSearch = !_searchQuery.empty();
        if (_clearSearchButton) _clearSearchButton->get_gameObject()->SetActive(hasSearch);
        if (_searchButton)
        {
            std::string label = !hasSearch ? "Search" : TruncateWithEllipsis(_searchQuery, 11);
            _searchButton->ApplyText(label);
        }
        Core::Presentation::SegmentedTabs::UpdateSearch(_searchButton, _clearSearchButton, hasSearch);
    }

    void PlayerScoresViewController::OpenRankings()
    {
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        UIElements::HideModalImmediate(_downloadModal);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_profileDetailView) _profileDetailView->Hide(false);
        RankingsSelected.Invoke();
    }

    void PlayerScoresViewController::SetNotice(std::string_view notice)
    {
        if (_noticeText) _noticeText->set_text(StringW(notice));
    }

    void PlayerScoresViewController::PreviousPage() { MovePage(-1); }
    void PlayerScoresViewController::NextPage() { MovePage(1); }

    bool PlayerScoresViewController::CanMove(int delta) const
    {
        if (_status == ListStatus::Loading) return false;
        return delta < 0 ? _page > 1 : _page < _totalPages;
    }

    void PlayerScoresViewController::MovePage(int delta)
    {
        if (!CanMove(delta)) return;
        _page += delta;
        Refresh({0.0f, delta > 0 ? -1.6f : 1.6f});
    }

    void PlayerScoresViewController::SetStatus(ListStatus status)
    {
        _status = status;
        if (_listContainer) _listContainer->get_gameObject()->SetActive(status == ListStatus::Loaded);
        if (_loadingContainer) _loadingContainer->get_gameObject()->SetActive(status == ListStatus::Loading);
        bool showMsg = status == ListStatus::Empty || status == ListStatus::Error;
        if (_messageContainer) _messageContainer->get_gameObject()->SetActive(showMsg);
        if (showMsg && _messageText)
        {
            if (status == ListStatus::Error)
            {
                _messageText->set_text(StringW(IsLocalTarget() ? "Couldn't load your scores" : "Couldn't load player scores"));
            }
            else if (!_searchQuery.empty())
            {
                _messageText->set_text(StringW(fmt::format("No scores matching \"{}\"", _searchQuery)));
            }
            else
            {
                _messageText->set_text(StringW(IsLocalTarget() ? "Nothing here yet, go play something" : "No scores here yet"));
            }
        }
        if (_previousPageButton) _previousPageButton->set_interactable(CanMove(-1));
        if (_nextPageButton) _nextPageButton->set_interactable(CanMove(1));
    }

    void PlayerScoresViewController::Refresh(UnityEngine::Vector2 revealFrom)
    {
        uint64_t gen = ++_refreshGen;
        SetStatus(ListStatus::Loading);

        if (!_playsService)
        {
            SetStatus(ListStatus::Error);
            return;
        }

        SafePtrUnity<PlayerScoresViewController> self(this);
        SafePtr<Players::Services::PlayerPlaysService> playsService(_playsService);
        std::string targetId = _targetPlayerId;
        auto tab = _tab;
        int page = _page;
        std::string search = _searchQuery;

        Utils::Async::Run([self, playsService, gen, targetId, tab, page, search, revealFrom]() {
            std::optional<Core::Api::Paging::PagedResult<Data::PlayerPlay>> result;
            try
            {
                if (playsService)
                {
                    result = playsService->GetPage(targetId, tab, page, search);
                }
            }
            catch (const std::exception& ex)
            {
                ERROR("Failed to load player scores: {}", ex.what());
            }

            Utils::Async::Main([self, gen, result, revealFrom]() {
                if (!self || self->_refreshGen != gen) return;
                if (!result.has_value())
                {
                    self->SetStatus(ListStatus::Error);
                    return;
                }

                self->_totalPages = std::max(1, result->metadata.totalPages);
                self->_items = result->items;
                self->SetStatus(self->_items.empty() ? ListStatus::Empty : ListStatus::Loaded);
                if (self->_tableView)
                {
                    self->_tableView->ReloadData();
                    TableReveal::Reveal(self->_tableView, self->_animator, revealFrom);
                }
            });
        });
    }

    void PlayerScoresViewController::OnNameClicked()
    {
        if (!_profile.has_value()) return;
        UIElements::PlayClickSound();
        OpenProfileModal(_profile->id);
    }

    void PlayerScoresViewController::ShowProfileFromScore(const std::string& playerId)
    {
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (!playerId.empty())
        {
            OpenProfileModal(playerId);
        }
    }

    void PlayerScoresViewController::OpenProfileModal(const std::string& playerId)
    {
        if (playerId.empty() || !_profileDetailView) return;
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        UIElements::HideModalImmediate(_downloadModal);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        _profileDetailView->Show();
        _profileDetailView->ShowProfile(playerId);
    }

    void PlayerScoresViewController::OnProfileScoresSelected(const std::string& playerId)
    {
        if (playerId.empty()) return;
        std::string currentId = _profile.has_value()
            ? _profile->id
            : (!_targetPlayerId.empty() ? _targetPlayerId : (_gameSessionService ? _gameSessionService->GetLocalPlayerId() : ""));
        if (playerId != currentId)
        {
            PlayerScoresSelected.Invoke(playerId);
        }
    }

    void PlayerScoresViewController::ShowScore(const Data::PlayerPlay& play)
    {
        if (!_scoreDetailView) return;
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        UIElements::HideModalImmediate(_downloadModal);
        if (_profileDetailView) _profileDetailView->Hide(false);
        bool canReplay = _playsService && _playsService->ReplaySource(play, _targetPlayerId) != Players::Services::PlayReplaySource::None;
        bool hasStats = _playsService && _playsService->HasStats(play);
        std::function<void()> watchAction;
        if (canReplay)
        {
            watchAction = [this, play]() { WatchReplayFromModal(play); };
        }
        ScoreDetails::ScoreDetailView::StatsLoader statsLoader;
        if (hasStats)
        {
            SafePtr<Players::Services::PlayerPlaysService> playsServiceSafe(_playsService);
            statsLoader = [playsServiceSafe, play]() -> std::optional<Core::Api::Generated::ScoreStatsResponse> {
                return playsServiceSafe ? playsServiceSafe->GetScoreStats(play) : std::nullopt;
            };
        }
        _scoreDetailView->Show();
        _scoreDetailView->SetScoreInfo(
            play.score,
            play.leaderboard.status == Data::LeaderboardStatus::Ranked,
            play.displayAccuracy * 100.0,
            std::move(watchAction),
            _actionInProgress,
            std::move(statsLoader));
    }

    void PlayerScoresViewController::WatchReplayFromModal(const Data::PlayerPlay& play)
    {
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        StartReplay(play);
    }

    void PlayerScoresViewController::OpenMap(const Data::PlayerPlay& play)
    {
        if (_actionInProgress || !_playsService) return;
        auto map = _playsService->ResolveMap(play.leaderboard);
        if (!map.has_value())
        {
            if (_playsService->CanDownload(play.leaderboard))
            {
                PromptDownload(play, false);
            }
            else
            {
                SetNotice("Install " + play.leaderboard.songName + " to play this map");
            }
            return;
        }

        SetNotice("");
        MapSelected.Invoke(map->level, map->key);
    }

    void PlayerScoresViewController::StartReplay(const Data::PlayerPlay& play)
    {
        if (_actionInProgress || !_playsService) return;
        auto map = _playsService->ResolveMap(play.leaderboard);
        if (!map.has_value())
        {
            if (_playsService->CanDownload(play.leaderboard))
            {
                PromptDownload(play, true);
            }
            else
            {
                SetNotice("Install " + play.leaderboard.songName + " to watch this replay");
            }
            return;
        }

        _actionInProgress = true;
        uint64_t gen = ++_actionGen;
        SetNotice("Loading replay...");

        SafePtrUnity<PlayerScoresViewController> self(this);
        SafePtr<Players::Services::PlayerPlaysService> playsService(_playsService);
        SafePtr<GlobalNamespace::BeatmapLevel> levelSafe(map->level);
        SafeValueType<GlobalNamespace::BeatmapKey> beatmapKeySafe(map->key);

        Utils::Async::Run([self, playsService, gen, play, levelSafe, beatmapKeySafe]() {
            std::string error;
            bool ok = false;
            try
            {
                if (playsService && levelSafe)
                {
                    ok = playsService->StartReplay(play, {levelSafe.ptr(), *beatmapKeySafe}, error);
                }
            }
            catch (const std::exception& ex)
            {
                error = ex.what();
            }

            Utils::Async::Main([self, gen, ok, error]() {
                if (!self || self->_actionGen != gen) return;
                self->_actionInProgress = false;
                if (!ok)
                {
                    ERROR("Failed to start replay: {}", error);
                    self->SetNotice("Couldn't start the replay, error written to log");
                }
                else
                {
                    self->SetNotice("");
                }
            });
        });
    }

    void PlayerScoresViewController::PromptDownload(const Data::PlayerPlay& play, bool forReplay)
    {
        CancelDownload();
        _pendingDownloadPlay = play;
        _pendingDownloadForReplay = forReplay;
        _downloadStatus.clear();
        _downloadInProgress = false;
        if (_downloadCoverBinding) _downloadCoverBinding->Load(play.leaderboard.coverImage);
        UpdateDownloadModalUi();
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_profileDetailView) _profileDetailView->Hide(false);
        UIElements::ShowModal(_downloadModal);
    }

    void PlayerScoresViewController::ConfirmDownload()
    {
        if (_downloadInProgress || !_pendingDownloadPlay.has_value()) return;
        DownloadAndOpen(*_pendingDownloadPlay, _pendingDownloadForReplay);
    }

    void PlayerScoresViewController::CancelDownloadClicked()
    {
        CancelDownload();
        _pendingDownloadPlay.reset();
        if (_downloadModal) _downloadModal->Hide(true, nullptr);
    }

    void PlayerScoresViewController::DownloadAndOpen(const Data::PlayerPlay& play, bool forReplay)
    {
        if (!_playsService) return;
        CancelDownload();
        _downloadCts = std::make_shared<Live::CancellationSource>();
        auto token = _downloadCts->Token();
        _downloadInProgress = true;
        _downloadStatus = "Downloading from BeatSaver...";
        UpdateDownloadModalUi();

        SafePtrUnity<PlayerScoresViewController> self(this);
        SafePtr<Players::Services::PlayerPlaysService> playsService(_playsService);

        Utils::Async::Run([self, playsService, play, forReplay, token]() {
            std::optional<Players::Services::ResolvedBeatmap> resolved;
            bool failed = false;
            try
            {
                if (playsService)
                {
                    resolved = playsService->DownloadAndResolveMap(
                        play.leaderboard,
                        [self, token](const std::string& status) {
                            Utils::Async::Main([self, token, status]() {
                                if (!self || token.IsCancellationRequested() || !self->get_isActiveAndEnabled()) return;
                                self->_downloadStatus = status;
                                self->UpdateDownloadModalUi();
                            });
                        },
                        token);
                }
            }
            catch (const Live::OperationCanceledException&)
            {
                return;
            }
            catch (const std::exception& ex)
            {
                ERROR("Failed to download map {}: {}", play.leaderboard.songName, ex.what());
                failed = true;
            }

            SafePtr<GlobalNamespace::BeatmapLevel> levelSafe(resolved.has_value() ? resolved->level : nullptr);
            GlobalNamespace::BeatmapKey key = resolved.has_value() ? resolved->key : GlobalNamespace::BeatmapKey{};
            bool hasResolved = resolved.has_value() && levelSafe;

            Utils::Async::Main([self, token, play, forReplay, failed, hasResolved, levelSafe, key]() {
                if (!self || token.IsCancellationRequested() || !self->get_isActiveAndEnabled()) return;
                bool modalStillOpen = self->_downloadModal && self->_downloadModal->get_gameObject()->get_activeInHierarchy();
                self->_downloadInProgress = false;

                if (failed)
                {
                    self->_downloadStatus = "Couldn't download this map from BeatSaver.";
                    self->UpdateDownloadModalUi();
                    return;
                }
                if (!hasResolved)
                {
                    self->_downloadStatus = "Downloaded map couldn't be loaded for this difficulty.";
                    self->UpdateDownloadModalUi();
                    return;
                }

                self->_downloadStatus.clear();
                self->_pendingDownloadPlay.reset();
                self->UpdateDownloadModalUi();
                UIElements::HideModalImmediate(self->_downloadModal);
                if (!modalStillOpen) return;

                self->SetNotice("");
                if (forReplay)
                {
                    self->StartReplay(play);
                }
                else
                {
                    self->MapSelected.Invoke(levelSafe.ptr(), key);
                }
            });
        });
    }

    void PlayerScoresViewController::CancelDownload()
    {
        if (_downloadCts)
        {
            _downloadCts->Cancel();
            _downloadCts.reset();
        }
        if (_downloadInProgress)
        {
            _downloadInProgress = false;
            UpdateDownloadModalUi();
        }
    }

    void PlayerScoresViewController::UpdateDownloadModalUi()
    {
        if (_pendingDownloadPlay.has_value())
        {
            const auto& board = _pendingDownloadPlay->leaderboard;
            if (_downloadTitleText) _downloadTitleText->set_text(StringW(TruncateWithEllipsis(board.songName, 34)));
            if (_downloadSubtitleText)
            {
                std::string diff = LeaderboardStyle::DifficultyLabel(board.BeatmapDifficulty(), board.CharacteristicName());
                std::string sub = fmt::format("{}  \xC2\xB7  {}  \xC2\xB7  {}", diff, board.songAuthorName, board.levelAuthorName);
                _downloadSubtitleText->set_text(StringW(TruncateWithEllipsis(sub, 48)));
            }
            if (_downloadPromptText)
            {
                _downloadPromptText->set_text(StringW(_pendingDownloadForReplay
                    ? "You don't have this map installed. Download it from BeatSaver to watch this replay?"
                    : "You don't have this map installed. Download it from BeatSaver?"));
            }
        }
        if (_downloadSpinner) _downloadSpinner->SetActive(_downloadInProgress);
        if (_downloadStatusText) _downloadStatusText->set_text(StringW(_downloadStatus));
        if (_confirmDownloadButton) _confirmDownloadButton->get_gameObject()->SetActive(!_downloadInProgress);
    }
}
