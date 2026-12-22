#include "Utils/SafePtr.hpp"
#include "Features/MainMenu/MainFlow/GlobalLeaderboard/GlobalViewController.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Presentation/SegmentedTabs.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/MainMenu/MainFlow/GlobalLeaderboard/RankingsRowView.hpp"
#include "Utils/AsyncUtils.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <HMUI/TableViewSelectionType.hpp>
#include <UnityEngine/Application.hpp>
#include <UnityEngine/GameObject.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cctype>

DEFINE_TYPE(ScoreSaber::UI::ViewControllers, GlobalViewController);

namespace ScoreSaber::UI::ViewControllers
{
    using namespace ScoreSaber::Features::Leaderboards::UI;
    using ScoreSaber::Features::MainMenu::MainFlow::GlobalLeaderboard::RankingsRowView;
    using ScoreSaber::Data::GlobalPlayerScope;

    namespace
    {
        constexpr GlobalPlayerScope Scopes[] = {
            GlobalPlayerScope::Global,
            GlobalPlayerScope::AroundPlayer,
            GlobalPlayerScope::Friends,
            GlobalPlayerScope::Country
        };
        const std::vector<std::string> ScopeLabels = {"Global", "Around you", "Friends", "Country"};
        const UnityEngine::Vector2 RevealFromBelow{0.0f, -1.6f};

        std::string Trim(std::string value)
        {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
            return value;
        }
    }

    void GlobalViewController::ctor()
    {
        INVOKE_CTOR();
    }

    void GlobalViewController::Construct(
        Features::Players::Services::GlobalPlayerQueryService* globalPlayerQueryService,
        Features::Players::Services::GameSessionService* gameSessionService,
        Core::Configuration::SettingsService* settings,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::UIAnimator* animator,
        Features::Realms::RealmSelection* realms)
    {
        _globalPlayerQueryService = globalPlayerQueryService;
        _gameSessionService = gameSessionService;
        _settings = settings;
        _materials = materials;
        _remoteImageService = remoteImageService;
        _animator = animator;
        _realms = realms;
        if (_realms)
        {
            SafePtrUnity<GlobalViewController> self(this);
            _realmChangedToken = _realms->Changed.Add([self]() {
                if (self) self->HandleRealmChanged();
            });
        }
    }

    StringW GlobalViewController::get_searchQuery() { return StringW(_searchQuery); }
    void GlobalViewController::set_searchQuery(StringW) {}

    void GlobalViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)
    {
        if (firstActivation)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::GlobalViewController_bsml, get_transform(), this);

            Core::Presentation::SegmentedTabs::Configure(_filterSegments, ScopeLabels, 3.1f, 74.0f, 5.2f);
            Core::Presentation::SegmentedTabs::AttachSearch(_filterSegments, _searchButton, _clearSearchButton);
            RankingsRowView::CreateHeader(_columnHeader);

            if (_rankingsList)
            {
                _tableView = _rankingsList->tableView;
                _tableSource = RecycledRowTableSource::Create(
                    "ScoreSaberRankingsRow",
                    RankingsRowView::RowHeight,
                    [this]() -> int32_t { return static_cast<int32_t>(_items.size()); },
                    [this](UnityEngine::GameObject* go) -> RecycledRowHandle {
                        auto* row = go->AddComponent<RankingsRowView*>();
                        row->Initialize(_remoteImageService, _materials, [this](const Data::Player& player) {
                            ShowProfile(player.id);
                        }, _animator);
                        return {row, row->Content, [row]() { row->ClearRow(); }};
                    },
                    [this](UnityEngine::MonoBehaviour* baseRow, int32_t idx) {
                        if (idx < 0 || static_cast<size_t>(idx) >= _items.size()) return;
                        auto* row = reinterpret_cast<RankingsRowView*>(baseRow);
                        std::string localId = _gameSessionService ? _gameSessionService->GetLocalPlayerId() : "";
                        const auto& item = _items[idx];
                        row->Bind(item.player, item.rankText, !localId.empty() && item.player.id == localId);
                    });

                if (_tableView)
                {
                    _tableView->set_selectionType(HMUI::TableViewSelectionType::None);
                    _tableView->SetDataSource(reinterpret_cast<HMUI::TableView::IDataSource*>(_tableSource), true);
                }
            }

            _profileDetailView = Features::Players::Profile::ProfileDetailView::Create(get_transform());
            if (_profileDetailView)
            {
                _scoresSelectedToken = _profileDetailView->ScoresSelected.Add([this](const std::string& playerId) {
                    PlayerScoresSelected.Invoke(playerId);
                });
            }

            _pendingRefresh = false;
            ApplyScope();
            UpdateSearchUi();
            Refresh(RevealFromBelow);
            return;
        }

        if (_pendingRefresh)
        {
            _pendingRefresh = false;
            ApplyScope();
            UpdateSearchUi();
            Refresh(RevealFromBelow);
        }
        else if (_status == ListStatus::Loading || _status == ListStatus::Error)
        {
            Refresh(RevealFromBelow);
        }
    }

    void GlobalViewController::DidDeactivate(bool, bool)
    {
        ++_refreshGen;
        if (_realmSwitcher) _realmSwitcher->Hide(false);
        UIElements::HideModalImmediate(_faqModal);
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        if (_profileDetailView) _profileDetailView->Hide(false);
    }

    void GlobalViewController::OnDestroy()
    {
        ++_refreshGen;
        if (_realms && _realmChangedToken != 0)
        {
            _realms->Changed.Remove(_realmChangedToken);
            _realmChangedToken = 0;
        }
        if (_profileDetailView && _scoresSelectedToken != 0)
        {
            _profileDetailView->ScoresSelected.Remove(_scoresSelectedToken);
            _scoresSelectedToken = 0;
        }
    }

    void GlobalViewController::HandleRealmChanged()
    {
        _page = 1;
        if (_profileDetailView) _profileDetailView->Hide(false);
        if (get_isActivated())
        {
            Refresh(RevealFromBelow);
        }
        else
        {
            _pendingRefresh = true;
        }
    }

    void GlobalViewController::Prepare(GlobalPlayerScope scope, int page)
    {
        _scope = scope == GlobalPlayerScope::Country ? LocationScope() : scope;
        _searchQuery.clear();
        _page = std::max(1, page);
        if (!_tableSource) return;

        ApplyScope();
        UpdateSearchUi();
        if (get_isActivated())
        {
            _pendingRefresh = false;
            Refresh(RevealFromBelow);
        }
        else
        {
            _pendingRefresh = true;
        }
    }

    void GlobalViewController::FilterSelected(HMUI::SegmentedControl*, int index)
    {
        if (index >= 0 && index < static_cast<int>(std::size(Scopes)))
        {
            SelectScope(Scopes[index]);
        }
    }

    void GlobalViewController::SelectScope(GlobalPlayerScope scope)
    {
        if (scope == GlobalPlayerScope::Country)
        {
            scope = LocationScope();
        }
        if (scope == _scope) return;

        _scope = scope;
        if (_scope == GlobalPlayerScope::AroundPlayer && !_searchQuery.empty())
        {
            _searchQuery.clear();
            UpdateSearchUi();
        }
        _page = 1;
        ApplyScope();
        Refresh(RevealFromBelow);
    }

    void GlobalViewController::ApplyScope()
    {
        if (!_filterSegments) return;
        GlobalPlayerScope scope = _scope == GlobalPlayerScope::Region ? GlobalPlayerScope::Country : _scope;
        int index = -1;
        for (int i = 0; i < static_cast<int>(std::size(Scopes)); ++i)
        {
            if (Scopes[i] == scope)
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

    void GlobalViewController::ApplySearch(std::string value)
    {
        std::string normalized = Trim(std::move(value));
        if (normalized == _searchQuery) return;

        _searchQuery = std::move(normalized);
        if (!_searchQuery.empty() && _scope == GlobalPlayerScope::AroundPlayer)
        {
            _scope = GlobalPlayerScope::Global;
            ApplyScope();
        }
        _page = 1;
        UpdateSearchUi();
        Refresh(RevealFromBelow);
    }

    void GlobalViewController::UpdateSearchUi()
    {
        bool hasSearch = !_searchQuery.empty();
        if (_clearSearchButton) _clearSearchButton->get_gameObject()->SetActive(hasSearch);
        if (_searchButton)
        {
            std::string label = !hasSearch ? "Search" : (_searchQuery.size() > 11 ? _searchQuery.substr(0, 10) + "\xE2\x80\xA6" : _searchQuery);
            _searchButton->ApplyText(label);
        }
        Core::Presentation::SegmentedTabs::UpdateSearch(_searchButton, _clearSearchButton, hasSearch);
    }

    void GlobalViewController::OpenSearch()
    {
        UIElements::HideModalImmediate(_faqModal);
        if (_searchKeyboard)
        {
            _searchKeyboard->SetText(StringW(_searchQuery));
            UIElements::ShowModal(_searchKeyboard->modalView);
        }
    }

    void GlobalViewController::SearchEntered(StringW value)
    {
        ApplySearch(value ? static_cast<std::string>(value) : "");
    }

    void GlobalViewController::ClearSearch()
    {
        ApplySearch("");
    }

    void GlobalViewController::ShowFaq()
    {
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        UIElements::ShowModal(_faqModal);
    }

    void GlobalViewController::DismissFaq()
    {
        if (_faqModal) _faqModal->Hide(true, nullptr);
    }

    void GlobalViewController::MoreInfoClicked()
    {
        UnityEngine::Application::OpenURL(StringW(Core::Api::ScoreSaberUrls::RankingSystemWikiUrl));
    }

    void GlobalViewController::PreviousPage() { MovePage(-1); }
    void GlobalViewController::NextPage() { MovePage(1); }

    bool GlobalViewController::CanMove(int delta) const
    {
        if (_scope == GlobalPlayerScope::AroundPlayer || _status == ListStatus::Loading) return false;
        return delta < 0 ? _page > 1 : _page < _totalPages;
    }

    void GlobalViewController::MovePage(int delta)
    {
        if (!CanMove(delta)) return;
        _page += delta;
        Refresh({0.0f, delta > 0 ? -1.6f : 1.6f});
    }

    void GlobalViewController::SetStatus(ListStatus status)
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
                _messageText->set_text("Couldn't load the rankings");
            }
            else if (!_searchQuery.empty())
            {
                _messageText->set_text(StringW(fmt::format("No players matching \"{}\"", _searchQuery)));
            }
            else
            {
                _messageText->set_text("No players here yet");
            }
        }
        if (_previousPageButton) _previousPageButton->set_interactable(CanMove(-1));
        if (_nextPageButton) _nextPageButton->set_interactable(CanMove(1));
    }

    void GlobalViewController::Refresh(UnityEngine::Vector2 revealFrom)
    {
        uint64_t gen = ++_refreshGen;
        SetStatus(ListStatus::Loading);

        if (!_globalPlayerQueryService)
        {
            SetStatus(ListStatus::Error);
            return;
        }

        SafePtrUnity<GlobalViewController> self(this);
        SafePtr<Features::Players::Services::GlobalPlayerQueryService> queryService(_globalPlayerQueryService);
        auto scope = _scope;
        int page = _page;
        std::string search = _searchQuery;

        Utils::Async::Run([self, queryService, gen, scope, page, search, revealFrom]() {
            std::optional<Data::GlobalPlayerPage> result;
            try
            {
                if (queryService)
                {
                    result = queryService->GetPlayerPage(scope, page, search);
                }
            }
            catch (const std::exception& ex)
            {
                ERROR("Failed to load global leaderboard: {}", ex.what());
            }

            Utils::Async::Main([self, gen, result, revealFrom]() {
                if (!self || self->_refreshGen != gen) return;
                if (!result.has_value())
                {
                    self->SetStatus(ListStatus::Error);
                    return;
                }

                self->_totalPages = result->totalPages;
                self->_items.clear();
                self->_items.reserve(result->players.size());
                for (size_t i = 0; i < result->players.size(); ++i)
                {
                    const auto& player = result->players[i];
                    self->_items.push_back({player, FormatRank(*result, static_cast<int>(i), player.rank)});
                }

                self->SetStatus(self->_items.empty() ? ListStatus::Empty : ListStatus::Loaded);
                if (self->_tableView)
                {
                    self->_tableView->ReloadData();
                    TableReveal::Reveal(self->_tableView, self->_animator, revealFrom);
                }
            });
        });
    }

    void GlobalViewController::ShowProfile(const std::string& playerId)
    {
        if (playerId.empty() || !_profileDetailView) return;
        UIElements::HideModalImmediate(_faqModal);
        if (_searchKeyboard) UIElements::HideModalImmediate(_searchKeyboard->modalView);
        _profileDetailView->Show();
        _profileDetailView->ShowProfile(playerId);
    }

    GlobalPlayerScope GlobalViewController::LocationScope() const
    {
        if (_settings && _settings->LocationFilterMode() == "Region")
        {
            return GlobalPlayerScope::Region;
        }
        return GlobalPlayerScope::Country;
    }

    std::string GlobalViewController::FormatRank(const Data::GlobalPlayerPage& page, int index, int globalRank)
    {
        std::string global = "#" + LeaderboardFormatting::Number(globalRank);
        if (page.scope == GlobalPlayerScope::Global || page.scope == GlobalPlayerScope::AroundPlayer)
        {
            return global;
        }

        int position = index + 1 + (page.page - 1) * Features::Players::Services::GlobalPlayerQueryService::PageSize;
        return fmt::format("#{} <size=70%><color={}>{}</color></size>",
            LeaderboardFormatting::Number(position), LeaderboardStyle::MutedHex, global);
    }
}
