#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardPanel.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Features/Replays/ReplayLoader.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Services/ReplayService.hpp"
#include "Utils/AsyncUtils.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <GlobalNamespace/LeaderboardTableCell.hpp>
#include <GlobalNamespace/LeaderboardTableView.hpp>
#include <GlobalNamespace/LevelStatsView.hpp>
#include <GlobalNamespace/LoadingControl.hpp>
#include <GlobalNamespace/ScaleRectTransformViewStateTransition.hpp>
#include <HMUI/HoverHint.hpp>
#include <HMUI/IconSegmentedControl.hpp>
#include <HMUI/SegmentedControlCell.hpp>
#include <HMUI/TableView.hpp>
#include <HMUI/ViewController.hpp>
#include <TMPro/TMP_Text.hpp>
#include <UnityEngine/AdditionalCanvasShaderChannels.hpp>
#include <UnityEngine/Canvas.hpp>
#include <UnityEngine/UI/Graphic.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/UI/Selectable.hpp>
#include <VRUIControls/VRGraphicRaycaster.hpp>
#include <bsml/shared/BSML.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cctype>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, ScoreSaberLeaderboardPanel);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        constexpr ScoreSaberLeaderboardPanel::Scope Scopes[] = {
            ScoreSaberLeaderboardPanel::Scope::Global,
            ScoreSaberLeaderboardPanel::Scope::AroundPlayer,
            ScoreSaberLeaderboardPanel::Scope::Friends,
            ScoreSaberLeaderboardPanel::Scope::Country
        };

        bool EqualsIgnoreCaseTrimmed(std::string_view value, std::string_view target)
        {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.remove_prefix(1);
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.remove_suffix(1);
            if (value.size() != target.size()) return false;
            for (size_t i = 0; i < value.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(value[i])) != std::tolower(static_cast<unsigned char>(target[i])))
                {
                    return false;
                }
            }
            return true;
        }

        void DisableHoverScale(UnityEngine::Component* button)
        {
            if (!button) return;
            auto transitions = button->GetComponentsInChildren<GlobalNamespace::ScaleRectTransformViewStateTransition*>(true);
            if (transitions)
            {
                for (auto* transition : transitions)
                {
                    if (transition)
                    {
                        UnityEngine::Object::DestroyImmediate(transition);
                    }
                }
            }
            if (auto icon = button->get_transform()->Find("Icon"))
            {
                icon->set_localScale(UnityEngine::Vector3::get_one());
            }
        }

        void ApplyControlButtonColors(Core::Presentation::BSML::ScoreSaberButton* button, bool active, bool mutedIconWhenInactive = false)
        {
            if (!button) return;
            auto borderColor = active ? LeaderboardStyle::Primary : LeaderboardStyle::Control;
            if (button->Background)
            {
                button->Background->set_defaultColor(borderColor);
                button->Background->set_color(borderColor);
            }
            if (button->Icon)
            {
                button->Icon->set_color(active
                    ? LeaderboardStyle::Primary
                    : (mutedIconWhenInactive ? LeaderboardStyle::Muted : LeaderboardStyle::Foreground));
            }
            if (button->Label)
            {
                button->Label->set_color(active ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);
            }
        }

        void ApplySortButtonVisuals(Core::Presentation::BSML::ScoreSaberButton* button, bool active, bool descending)
        {
            if (!button) return;
            std::string_view icon = active
                ? (descending ? "ScoreSaber.Resources.icons.caret-down.png" : "ScoreSaber.Resources.icons.caret-up.png")
                : "ScoreSaber.Resources.icons.chevrons-up-down.png";
            button->ApplyIcon(icon);
            ApplyControlButtonColors(button, active, true);
        }

        std::pair<UnityEngine::Color, UnityEngine::Color> StatusChipColors(std::optional<Data::LeaderboardStatus> status)
        {
            if (status.has_value())
            {
                switch (*status)
                {
                    case Data::LeaderboardStatus::Ranked:
                        return {LeaderboardStyle::WithAlpha(LeaderboardStyle::Ranked, 0.17f), LeaderboardStyle::RankedText};
                    case Data::LeaderboardStatus::Qualified:
                        return {LeaderboardStyle::WithAlpha(LeaderboardStyle::Qualified, 0.17f), LeaderboardStyle::QualifiedText};
                    case Data::LeaderboardStatus::Loved:
                        return {LeaderboardStyle::WithAlpha(LeaderboardStyle::Loved, 0.17f), LeaderboardStyle::LovedText};
                    default:
                        break;
                }
            }
            return {UnityEngine::Color::get_clear(), LeaderboardStyle::Muted};
        }
    }

    void ScoreSaberLeaderboardPanel::ctor()
    {
        INVOKE_CTOR();
    }

    ScoreSaberLeaderboardPanel* ScoreSaberLeaderboardPanel::Attach(GlobalNamespace::PlatformLeaderboardViewController* platformVC)
    {
        if (!platformVC) return nullptr;
        auto* existing = platformVC->GetComponentInChildren<ScoreSaberLeaderboardPanel*>(true);
        if (existing) return existing;

        auto* go = UnityEngine::GameObject::New_ctor("BSMLVerticalLayoutGroup");
        go->set_layer(5);
        auto* rect = go->AddComponent<UnityEngine::RectTransform*>();
        rect->SetParent(platformVC->get_transform(), false);
        UIElements::Stretch(rect);

        auto* panel = go->AddComponent<ScoreSaberLeaderboardPanel*>();
        panel->_platformVC = platformVC;
        panel->Initialize();
        return panel;
    }

    void ScoreSaberLeaderboardPanel::Initialize()
    {
        auto* container = BSML::Helpers::GetDiContainer();
        _settings = container->TryResolve<Core::Configuration::SettingsService*>();
        _remoteImageService = container->TryResolve<Core::Presentation::RemoteImageService*>();
        _materials = container->TryResolve<Core::Presentation::ScoreSaberUIMaterials*>();
        _deviceIcons = container->TryResolve<LeaderboardDeviceIconService*>();
        _animator = container->TryResolve<Core::Presentation::UIAnimator*>();
        _gameSessionService = container->TryResolve<Players::Services::GameSessionService*>();
        _localPlayerPanelSession = container->TryResolve<Players::Services::LocalPlayerPanelSession*>();
        _realms = container->TryResolve<Features::Realms::RealmSelection*>();
        if (_realms)
        {
            SafePtrUnity<ScoreSaberLeaderboardPanel> self(this);
            _realmChangedToken = _realms->Changed.Add([self]() {
                if (!self) return;
                if (self->_scoreDetailView) self->_scoreDetailView->Hide(false);
                if (self->_profileModal) self->_profileModal->Hide(false);
            });
        }
        _competeDirectoryService = container->TryResolve<Live::Compete::Services::CompeteDirectoryService*>();
        _ludusSession = container->TryResolve<Live::Ludus::Services::LudusSessionService*>();
        _menuNavigator = container->TryResolve<MainMenu::ScoreSaberMenuNavigator*>();
        _leaderboardMenu = container->TryResolve<LeaderboardMenu*>();
        _scoreDetailView = container->TryResolve<ScoreDetails::ScoreDetailView*>();
        _settingsModal = container->TryResolve<SettingsMenu::SettingsModal*>();
        _playerPlaysFilterModal = container->TryResolve<PlayerPlaysFilterModal*>();
        _localPlayStore = container->TryResolve<LocalPlays::Services::LocalPlayStore*>();

        auto* boardHostGo = UnityEngine::GameObject::New_ctor("ScoreSaberLeaderboardCanvas");
        _boardHost = boardHostGo;
        boardHostGo->set_layer(5);
        auto* boardHostRect = boardHostGo->AddComponent<UnityEngine::RectTransform*>();
        boardHostRect->SetParent(transform, false);
        boardHostRect->set_anchorMin({0.0f, 0.0f});
        boardHostRect->set_anchorMax({1.0f, 1.0f});
        boardHostRect->set_offsetMin({0.0f, -10.0f});
        boardHostRect->set_offsetMax({0.0f, 10.0f});
        auto* boardCanvas = boardHostGo->AddComponent<UnityEngine::Canvas*>();
        boardCanvas->set_additionalShaderChannels(static_cast<UnityEngine::AdditionalCanvasShaderChannels>(
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::TexCoord1) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::TexCoord2) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::Normal) |
            static_cast<int>(UnityEngine::AdditionalCanvasShaderChannels::Tangent)));
        VRUIControls::VRGraphicRaycaster* boardRaycaster = nullptr;
        if (container)
        {
            boardRaycaster = container->InstantiateComponent<VRUIControls::VRGraphicRaycaster*>(boardHostGo);
        }
        if (!boardRaycaster)
        {
            boardRaycaster = boardHostGo->AddComponent<VRUIControls::VRGraphicRaycaster*>();
        }
        if (boardRaycaster && !boardRaycaster->_physicsRaycaster)
        {
            if (auto* parentRaycaster = GetComponentInParent<VRUIControls::VRGraphicRaycaster*>())
            {
                boardRaycaster->_physicsRaycaster = parentRaycaster->_physicsRaycaster;
            }
        }

        _parser = BSML::parse_and_construct(IncludedAssets::ScoreSaberLeaderboardPanel_bsml, boardHostGo->get_transform(), this);

        InitializeStatusChip();
        DisableHoverScale(_upButton);
        DisableHoverScale(_downButton);

        if (_scopeSegmentedControl)
        {
            _scopeSegmentedControl->get_gameObject()->SetActive(true);
            auto* countryIcon = Core::Presentation::ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.country.png");
            auto items = ArrayW<HMUI::IconSegmentedControl::DataItem*>(static_cast<il2cpp_array_size_t>(std::size(Scopes)));
            items[0] = HMUI::IconSegmentedControl::DataItem::New_ctor(_platformVC ? _platformVC->_globalLeaderboardIcon.ptr() : nullptr, StringW("Global"), true);
            items[1] = HMUI::IconSegmentedControl::DataItem::New_ctor(_platformVC ? _platformVC->_aroundPlayerLeaderboardIcon.ptr() : nullptr, StringW("Around you"), true);
            items[2] = HMUI::IconSegmentedControl::DataItem::New_ctor(_platformVC ? _platformVC->_friendsLeaderboardIcon.ptr() : nullptr, StringW("Friends"), true);
            items[3] = HMUI::IconSegmentedControl::DataItem::New_ctor(countryIcon, StringW(LocationScopeHint()), true);
            _scopeSegmentedControl->SetData(items);

            if (auto* scopeRect = _scopeSegmentedControl->GetComponent<UnityEngine::RectTransform*>())
            {
                UnityEngine::Vector2 baseSize{0.0f, 0.0f};
                if (_platformVC && _platformVC->_scopeSegmentedControl)
                {
                    if (auto* platformScopeRect = _platformVC->_scopeSegmentedControl->GetComponent<UnityEngine::RectTransform*>())
                    {
                        baseSize = platformScopeRect->get_rect().get_size();
                        if (baseSize.x <= 0.0f || baseSize.y <= 0.0f)
                        {
                            baseSize = platformScopeRect->get_sizeDelta();
                        }
                    }
                }
                if (baseSize.x > 0.0f && baseSize.y > 0.0f)
                {
                    scopeRect->set_sizeDelta({baseSize.x, baseSize.y * static_cast<float>(std::size(Scopes)) / 3.0f});
                }
                else
                {
                    scopeRect->set_sizeDelta({8.0f, 28.0f});
                }
                scopeRect->set_anchoredPosition({0.0f, 0.0f});
            }
        }

        if (_leaderboardList)
        {
            _tableView = _leaderboardList->tableView;
            _tableDataSource = RecycledRowTableSource::Create(
                "ScoreSaberLeaderboardScoreRow",
                6.6f,
                [this]() -> int32_t { return static_cast<int32_t>(_items.size()); },
                [this](UnityEngine::GameObject* go) -> RecycledRowHandle {
                    auto* row = go->AddComponent<LeaderboardScoreRowView*>();
                    InitializeRow(row);
                    return {row, row->Content, [row]() { row->ClearRow(); }};
                },
                [this](UnityEngine::MonoBehaviour* rowBase, int32_t idx) {
                    if (idx < 0 || static_cast<size_t>(idx) >= _items.size()) return;
                    auto* row = reinterpret_cast<LeaderboardScoreRowView*>(rowBase);
                    const auto& score = _items[idx];
                    bool showSeparator = static_cast<size_t>(idx) + 1 < _items.size();
                    if (score.isPlayerPlayHistory)
                    {
                        row->Bind(score, _ranked, score.score.personalBest, showSeparator, _state.pageStartRank + idx);
                    }
                    else
                    {
                        std::string localId = _gameSessionService ? _gameSessionService->GetLocalPlayerId() : "";
                        bool highlighted = !localId.empty() && score.score.leaderboardPlayerInfo.id == localId;
                        row->Bind(score, _ranked, highlighted, showSeparator);
                    }
                });
            if (_tableView)
            {
                _tableView->set_selectionType(HMUI::TableViewSelectionType::None);
                _tableView->SetDataSource(reinterpret_cast<HMUI::TableView::IDataSource*>(_tableDataSource), true);
            }
        }

        if (_personalBestRow)
        {
            auto* pbGo = UnityEngine::GameObject::New_ctor("ScoreSaberPersonalBestRow");
            pbGo->set_layer(5);
            auto* pbRect = pbGo->AddComponent<UnityEngine::RectTransform*>();
            pbRect->SetParent(_personalBestRow, false);
            _personalBestView = pbGo->AddComponent<LeaderboardScoreRowView*>();
            InitializeRow(_personalBestView);
        }

        _panelView = PanelView::Create(transform, _settings, _remoteImageService, _materials, _deviceIcons, _animator);
        if (_panelView)
        {
            _menuToken = _panelView->MenuSelected.Add([this]() {
                if (_leaderboardMenu && _panelView->MenuButton())
                {
                    bool signedIn = HasAuthenticatedGameSession();
                    _leaderboardMenu->Show(_panelView->MenuButton(), signedIn && _hasActiveTournaments, signedIn);
                }
            });
            _panelProfileToken = _panelView->ProfileSelected.Add([this]() {
                if (_gameSessionService)
                {
                    auto localId = _gameSessionService->GetLocalPlayerId();
                    if (!localId.empty())
                    {
                        OpenPlayerProfile(localId);
                        return;
                    }
                }
                if (_menuNavigator) _menuNavigator->ShowMyProfile();
            });
            _panelGlobalRankToken = _panelView->GlobalRankSelected.Add([this]() {
                if (_menuNavigator) _menuNavigator->ShowGlobalAroundPlayer();
            });
            _panelCountryRankToken = _panelView->CountryRankSelected.Add([this]() {
                if (_menuNavigator)
                {
                    int countryRank = 0;
                    if (_localPlayerPanelSession)
                    {
                        auto st = _localPlayerPanelSession->CurrentState();
                        if (st.player.has_value()) countryRank = st.player->countryRank;
                    }
                    _menuNavigator->ShowCountryAroundPlayer(countryRank);
                }
            });
            _panelSignInToken = _panelView->SignInSelected.Add([this]() {
                OpenPairingModal();
            });
            _panelRetryToken = _panelView->RetrySelected.Add([this]() {
                if (_gameSessionService)
                {
                    _gameSessionService->EnsureAuthenticated(true, [](auto) {
                        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::RefreshLeaderboard();
                    });
                }
            });
        }

        if (_leaderboardMenu)
        {
            _menuProfileToken = _leaderboardMenu->ProfileSelected.Add([this]() {
                if (_menuNavigator) _menuNavigator->ShowMyProfile();
            });
            _menuRankingsToken = _leaderboardMenu->RankingsSelected.Add([this]() {
                if (_menuNavigator) _menuNavigator->ShowMain();
            });
            _menuCompeteToken = _leaderboardMenu->CompeteSelected.Add([this]() {
                if (_menuNavigator) _menuNavigator->ShowCompete();
            });
            _menuSettingsToken = _leaderboardMenu->SettingsSelected.Add([this]() {
                if (_settingsModal) _settingsModal->Show(transform);
            });
            _menuAboutToken = _leaderboardMenu->AboutSelected.Add([this]() {
                if (_menuNavigator) _menuNavigator->ShowAbout();
            });
        }

        if (_scoreDetailView)
        {
            _scoreDetailView->Attach(transform);
            _scoreDetailProfileToken = _scoreDetailView->ShowProfile.Add([this](const std::string& playerId) {
                _scoreDetailView->Hide();
                OpenPlayerProfile(playerId);
            });
        }

        if (_settingsModal)
        {
            _settingsSignInToken = _settingsModal->SignInRequested.Add([this]() {
                OpenPairingModal();
            });
        }

        if (_playerPlaysFilterModal)
        {
            _playerPlaysFilterModal->FilterChanged = [](Data::PlayerPlaysFilter filter) {
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::SetPlayerPlaysFilter(filter);
            };
        }

        if (_gameSessionService)
        {
            SafePtrUnity<ScoreSaberLeaderboardPanel> self(this);
            _loginStatusToken = _gameSessionService->AddLoginStatusChangedHandler([self](Players::Services::GameSessionService::LoginStatus status, const std::string&) {
                if (!self) return;
                if (status == Players::Services::GameSessionService::LoginStatus::Success)
                {
                    self->RefreshTournamentActionVisibility();
                    return;
                }
                self->_hasActiveTournaments = false;
                self->CancelTournamentActionRefresh();
            });
            if (HasAuthenticatedGameSession())
            {
                RefreshTournamentActionVisibility();
            }
        }

        if (_localPlayerPanelSession)
        {
            ApplyPlayerPanelState(_localPlayerPanelSession->CurrentState());
        }

        if (_personalBestView)
        {
            _personalBestView->ClearRow();
        }
        ApplyState(Data::LeaderboardScreenState::Loading(1, false));
        SelectScopeIcon();
        if (_boardHost) _boardHost->SetActive(false);
        if (_panelView) _panelView->get_gameObject()->SetActive(false);
    }

    void ScoreSaberLeaderboardPanel::InitializeStatusChip()
    {
        if (_statusChipRoot)
        {
            constexpr float radius = 0.75f;
            auto* housing = UIElements::CreateImage(_statusChipRoot, "StatusChipHousing", {0.0f, 0.0f}, {0.0f, 0.0f});
            UIElements::Stretch(housing->get_rectTransform());
            housing->get_transform()->SetAsFirstSibling();
            housing->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>()->set_ignoreLayout(true);
            if (_materials) _materials->ConfigureRoundedRect(housing, radius);
            UIElements::Skew(housing);
            housing->set_color({0.03f, 0.05f, 0.09f, 0.44f});
        }

        if (_statusChipBadge)
        {
            _statusChipSegmentFill = UIElements::CreateImage(_statusChipBadge, "StatusChipSegment", {0.0f, 0.0f}, {0.0f, 0.0f});
            UIElements::Stretch(_statusChipSegmentFill->get_rectTransform());
            _statusChipSegmentFill->get_transform()->SetAsFirstSibling();
            _statusChipSegmentFill->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>()->set_ignoreLayout(true);
            if (_materials) _materials->ConfigureRoundedRect(_statusChipSegmentFill, 0.75f);
            UIElements::Skew(_statusChipSegmentFill);

            auto [segmentColor, labelColor] = StatusChipColors(std::nullopt);
            _statusChipSegmentFill->set_color(segmentColor);
            if (_statusChipLabel) _statusChipLabel->set_color(labelColor);
        }
    }

    std::string ScoreSaberLeaderboardPanel::LocationScopeHint() const
    {
        return _settings && EqualsIgnoreCaseTrimmed(_settings->LocationFilterMode(), "Region") ? "Region" : "Country";
    }

    void ScoreSaberLeaderboardPanel::UpdateLocationScopeHint()
    {
        if (!_scopeSegmentedControl || !_scopeSegmentedControl->_cells || _scopeSegmentedControl->_cells->get_Count() < static_cast<int>(std::size(Scopes)))
        {
            return;
        }

        std::string hint = LocationScopeHint();
        auto locationCell = _scopeSegmentedControl->_cells->get_Item(static_cast<int>(std::size(Scopes)) - 1);
        if (auto* hoverHint = locationCell ? locationCell->GetComponentInChildren<HMUI::HoverHint*>(true) : nullptr)
        {
            StringW hintStr(hint);
            if (!hoverHint->get_text() || static_cast<std::string>(hoverHint->get_text()) != hint)
            {
                hoverHint->set_text(hintStr);
            }
        }
    }

    bool ScoreSaberLeaderboardPanel::IsLocalPlayerInCurrentScores(const Data::LeaderboardScreenState& state, bool scoresActive) const
    {
        if (!scoresActive || !state.leaderboard.has_value() || !state.leaderboard->leaderboardMap.has_value())
        {
            return false;
        }

        const auto& scores = state.leaderboard->leaderboardMap->scores;
        if (scores.empty())
        {
            return false;
        }

        std::string localPlayerId = _gameSessionService ? _gameSessionService->GetLocalPlayerId() : "";
        if (localPlayerId.empty() && state.leaderboard->leaderboardMap->playerScore.has_value())
        {
            localPlayerId = state.leaderboard->leaderboardMap->playerScore->score.leaderboardPlayerInfo.id.value_or("");
        }
        if (localPlayerId.empty())
        {
            return false;
        }

        for (const auto& entry : scores)
        {
            if (entry.score.leaderboardPlayerInfo.id == localPlayerId)
            {
                return true;
            }
        }
        return false;
    }

    bool ScoreSaberLeaderboardPanel::ShouldShowPersonalBestRow(const Data::LeaderboardScreenState& state, bool scoresActive, bool myPlaysEntryActive, bool myPlaysControlsActive) const
    {
        using Data::Private::LeaderboardElement;
        using Data::Private::PersonalBestRowMode;
        if (myPlaysEntryActive || myPlaysControlsActive ||
            !state.leaderboard.has_value() || !state.leaderboard->leaderboardMap.has_value() ||
            !state.leaderboard->leaderboardMap->playerScore.has_value() || !_settings)
        {
            return false;
        }

        if (!_settings->Shows(LeaderboardElement::PersonalBest) || _settings->PersonalBestRowMode() == PersonalBestRowMode::Hidden)
        {
            return false;
        }

        if (_settings->PersonalBestRowMode() == PersonalBestRowMode::HideWhenListed && IsLocalPlayerInCurrentScores(state, scoresActive))
        {
            return false;
        }

        return true;
    }

    void ScoreSaberLeaderboardPanel::InitializeRow(LeaderboardScoreRowView* row)
    {
        if (!row) return;
        UnityEngine::UI::Image* separatorTemplate = nullptr;
        if (_platformVC && _platformVC->_leaderboardTableView && _platformVC->_leaderboardTableView->_cellPrefab)
        {
            separatorTemplate = _platformVC->_leaderboardTableView->_cellPrefab->_separatorImage.ptr();
        }
        row->Initialize(
            _settings,
            _remoteImageService,
            _materials,
            _deviceIcons,
            [this](const Data::ScoreMap& scoreMap) { OpenScoreDetails(scoreMap); },
            [this](const std::string& playerId) { OpenPlayerProfile(playerId); },
            _animator,
            separatorTemplate);
    }

    void ScoreSaberLeaderboardPanel::ShowForSupportedMap()
    {
        _showingForSupportedMap = true;
        get_gameObject()->SetActive(true);
        if (_boardHost) _boardHost->SetActive(true);
        if (_panelView) _panelView->get_gameObject()->SetActive(true);
        HidePlatformControls();
    }

    void ScoreSaberLeaderboardPanel::SyncPlatformControls()
    {
        if (!_showingForSupportedMap) return;
        ShiftExternalHeaderControls();
    }

    void ScoreSaberLeaderboardPanel::HideForUnsupportedMap()
    {
        _showingForSupportedMap = false;
        HideModals();
        if (_boardHost) _boardHost->SetActive(false);
        if (_panelView) _panelView->get_gameObject()->SetActive(false);
        RestorePlatformControls();
    }

    void ScoreSaberLeaderboardPanel::OnDisable()
    {
        if (!_showingForSupportedMap) return;
        _showingForSupportedMap = false;
        HideModals();
        if (_boardHost) _boardHost->SetActive(false);
        if (_panelView) _panelView->get_gameObject()->SetActive(false);
        RestorePlatformControls();
        UnityW<GlobalNamespace::PlatformLeaderboardViewController> platformVC(_platformVC);
        if (platformVC && platformVC->get_gameObject()->get_activeInHierarchy())
        {
            platformVC->RefreshLevelStats();
        }
    }

    void ScoreSaberLeaderboardPanel::HideModals()
    {
        if (_leaderboardMenu) _leaderboardMenu->Hide(false);
        if (_scoreDetailView) _scoreDetailView->Hide(false);
        if (_settingsModal) _settingsModal->Hide(false);
        if (_playerPlaysFilterModal) _playerPlaysFilterModal->Hide(false);
        if (_realmSwitcher) _realmSwitcher->Hide(false);
        if (_profileModal) _profileModal->Hide(false);
        if (_pairingModal) _pairingModal->Hide(false);
    }

    void ScoreSaberLeaderboardPanel::ApplyState(const Data::LeaderboardScreenState& state)
    {
        using Data::Private::LeaderboardElement;
        _state = state;
        UpdateLocationScopeHint();

        bool scoresActive = state.status == Data::LeaderboardScreenStatus::Loaded;
        bool loadingActive = state.status == Data::LeaderboardScreenStatus::Loading;
        bool errorActive = !scoresActive && !loadingActive;
        bool myPlaysEntryActive = _scope == Scope::AroundPlayer && !state.viewingPlayerPlays;
        bool myPlaysControlsActive = _scope == Scope::AroundPlayer && state.viewingPlayerPlays;
        bool hasPersonalBest = ShouldShowPersonalBestRow(state, scoresActive, myPlaysEntryActive, myPlaysControlsActive);
        bool footerActive = hasPersonalBest || myPlaysEntryActive || myPlaysControlsActive;
        bool statusChipActive = !loadingActive && _settings && _settings->Shows(LeaderboardElement::StatusChip);

        if (_scoresRoot) _scoresRoot->get_gameObject()->SetActive(scoresActive);
        if (_loadingRoot) _loadingRoot->get_gameObject()->SetActive(loadingActive);
        if (_errorState) _errorState->get_gameObject()->SetActive(errorActive);
        if (_personalBestSeparator) _personalBestSeparator->get_gameObject()->SetActive(footerActive);
        if (_personalBestRow) _personalBestRow->get_gameObject()->SetActive(hasPersonalBest);
        if (_myPlaysEntryRow) _myPlaysEntryRow->get_gameObject()->SetActive(myPlaysEntryActive);
        if (_myPlaysControlsRow) _myPlaysControlsRow->get_gameObject()->SetActive(myPlaysControlsActive);
        if (_statusChipRoot) _statusChipRoot->get_gameObject()->SetActive(statusChipActive);
        if (_upButton) _upButton->set_interactable(state.canPageUp);
        if (_downButton) _downButton->set_interactable(state.canPageDown);

        if (_errorTitle) _errorTitle->set_text(StringW(FormatErrorTitle(state)));
        if (_errorText) _errorText->set_text(StringW(state.errorText));
        if (_statusChipLabel) _statusChipLabel->set_text(StringW(FormatStatusChip(state)));

        std::optional<Data::LeaderboardStatus> status;
        double stars = 0.0;
        if (state.leaderboard.has_value() && state.leaderboard->leaderboardMap.has_value())
        {
            const auto& details = state.leaderboard->leaderboardMap->leaderboardInfo.leaderboard;
            status = details.status;
            stars = details.stars;
        }

        bool showStars = !loadingActive && status.has_value() && *status == Data::LeaderboardStatus::Ranked && stars > 0.0;
        if (_statusStarsRoot) _statusStarsRoot->get_gameObject()->SetActive(showStars);
        if (_statusStarsText)
        {
            _statusStarsText->set_text(StringW(showStars ? fmt::format("{:.2f}", stars) : ""));
        }

        auto [segmentColor, labelColor] = StatusChipColors(status);
        if (!loadingActive && (!_hasShownStatus || status != _shownStatus))
        {
            _hasShownStatus = true;
            _shownStatus = status;
            if (_statusChipSegmentFill)
            {
                if (_animator)
                {
                    _animator->FadeColor(_statusChipSegmentFill, segmentColor, Core::Presentation::UIAnimator::Standard);
                }
                else
                {
                    _statusChipSegmentFill->set_color(segmentColor);
                }
            }
            if (_statusChipLabel)
            {
                _statusChipLabel->set_color(labelColor);
            }
            if (_animator && _statusChipRoot)
            {
                _animator->Pop(_statusChipRoot);
            }
        }

        _ranked = status.has_value() && *status == Data::LeaderboardStatus::Ranked;
        _items.clear();
        if (scoresActive && state.leaderboard.has_value() && state.leaderboard->leaderboardMap.has_value())
        {
            _items = state.leaderboard->leaderboardMap->scores;
        }

        int revealed = 0;
        if (_tableView)
        {
            _tableView->ReloadData();
            if (scoresActive)
            {
                _tableView->ScrollToCellWithIdx(0, HMUI::TableView::ScrollPositionType::Beginning, false);
                revealed = TableReveal::Reveal(_tableView, _animator, {0.0f, 1.6f * _revealFrom});
            }
        }

        if (_personalBestView)
        {
            if (hasPersonalBest)
            {
                _personalBestView->Bind(*state.leaderboard->leaderboardMap->playerScore, _ranked, false, false, std::nullopt, true);
                if (_animator && _personalBestView->Content)
                {
                    if (scoresActive)
                    {
                        _animator->Appear(_personalBestView->Content, {0.0f, -1.6f}, Core::Presentation::UIAnimator::Standard,
                                          static_cast<float>(revealed) * Core::Presentation::UIAnimator::Step + 0.06f);
                    }
                    else
                    {
                        _animator->ResetAppear(_personalBestView->Content);
                    }
                }
            }
            else
            {
                _personalBestView->ClearRow();
            }
        }

        UpdatePlayerPlaysControls(state.playerPlaysOptions);

        if (errorActive && state.status != _shownScreenStatus && _animator && _errorState)
        {
            _animator->Settle(_errorState);
        }

        _shownScreenStatus = state.status;
        _revealFrom = -1.0f;

        if (_showingForSupportedMap)
        {
            HidePlatformControls();
        }
    }

    void ScoreSaberLeaderboardPanel::ApplyPlayerPanelState(const Data::LocalPlayerPanelState& state, bool showSignIn, bool showRetry, std::string_view retryMessage)
    {
        if (_panelView)
        {
            _panelView->ApplyState(state, showSignIn, showRetry, retryMessage);
        }
    }

    void ScoreSaberLeaderboardPanel::SetUploadState(bool uploading, bool success, const std::string& errorMessage)
    {
        if (!_panelView) return;
        if (uploading)
        {
            _panelView->SetPromptInfo("Uploading score", true);
        }
        else if (success)
        {
            _panelView->SetPromptSuccess("Score uploaded!", false, 3.0f);
        }
        else
        {
            _panelView->SetPromptError(errorMessage.empty() ? "Upload failed" : errorMessage, false, 4.0f);
        }
    }

    void ScoreSaberLeaderboardPanel::AllowReplayWatching(bool allow)
    {
        _allowReplayWatching = allow;
        if (_scoreDetailView) _scoreDetailView->AllowReplayWatching(allow);
    }

    void ScoreSaberLeaderboardPanel::OpenPairingModal()
    {
        if (!_pairingModal)
        {
            _pairingModal = Players::UI::QuestPairingModal::Create(transform);
        }
        if (_pairingModal)
        {
            _pairingModal->Show();
        }
    }

    void ScoreSaberLeaderboardPanel::UpClicked()
    {
        _revealFrom = 1.0f;
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::DirectionalButtonClicked(ScoreSaber::UI::Other::ScoreSaberLeaderboardView::PageDirection::Up);
    }

    void ScoreSaberLeaderboardPanel::DownClicked()
    {
        _revealFrom = -1.0f;
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::DirectionalButtonClicked(ScoreSaber::UI::Other::ScoreSaberLeaderboardView::PageDirection::Down);
    }

    void ScoreSaberLeaderboardPanel::MyPlaysClicked()
    {
        _revealFrom = -1.0f;
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::TogglePlayerPlays();
    }

    void ScoreSaberLeaderboardPanel::SortAccuracyClicked()
    {
        _revealFrom = -1.0f;
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::TogglePlayerPlaysSort(Data::PlayerPlaysSortField::Accuracy);
    }

    void ScoreSaberLeaderboardPanel::SortTimeClicked()
    {
        _revealFrom = -1.0f;
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::TogglePlayerPlaysSort(Data::PlayerPlaysSortField::Time);
    }

    void ScoreSaberLeaderboardPanel::FilterPlaysClicked()
    {
        if (_playerPlaysFilterModal)
        {
            HideModals();
            _playerPlaysFilterModal->Show(transform);
        }
    }

    void ScoreSaberLeaderboardPanel::UpdatePlayerPlaysControls(const Data::PlayerPlaysViewOptions& options)
    {
        if (!_sortAccuracyButton || !_sortTimeButton || !_filterPlaysButton)
        {
            return;
        }
        if (_shownPlayerPlaysOptions.has_value() && *_shownPlayerPlaysOptions == options)
        {
            return;
        }

        _shownPlayerPlaysOptions = options;
        ApplySortButtonVisuals(_sortAccuracyButton, options.sortField == Data::PlayerPlaysSortField::Accuracy, options.sortDescending);
        ApplySortButtonVisuals(_sortTimeButton, options.sortField == Data::PlayerPlaysSortField::Time, options.sortDescending);

        int enabledFilters = options.filter.EnabledCount();
        bool filtered = enabledFilters < 4;
        _filterPlaysButton->ApplyText(filtered ? fmt::format("Filters ({}/4)", enabledFilters) : "Filters");
        ApplyControlButtonColors(_filterPlaysButton, filtered);
    }

    void ScoreSaberLeaderboardPanel::ScopeSelected(HMUI::SegmentedControl*, int index)
    {
        if (index >= 0 && index < static_cast<int>(std::size(Scopes)))
        {
            SelectScope(Scopes[index]);
        }
    }

    void ScoreSaberLeaderboardPanel::SelectScope(Scope scope)
    {
        _scope = scope;
        SelectScopeIcon();
        using ScoresScope = GlobalNamespace::PlatformLeaderboardsModel::ScoresScope;
        switch (scope)
        {
            case Scope::Global:
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::ChangeScope(ScoresScope::Global, false);
                break;
            case Scope::AroundPlayer:
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::ChangeScope(ScoresScope::AroundPlayer, false);
                break;
            case Scope::Friends:
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::ChangeScope(ScoresScope::Friends, false);
                break;
            case Scope::Country:
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::ChangeScope(ScoresScope::Global, true);
                break;
        }
    }

    void ScoreSaberLeaderboardPanel::SelectScopeIcon()
    {
        if (!_scopeSegmentedControl) return;
        int index = -1;
        for (int i = 0; i < static_cast<int>(std::size(Scopes)); ++i)
        {
            if (Scopes[i] == _scope)
            {
                index = i;
                break;
            }
        }
        if (index >= 0 && _scopeSegmentedControl->_cells && index < _scopeSegmentedControl->_cells->get_Count())
        {
            _scopeSegmentedControl->SelectCellWithNumber(index);
        }
    }

    void ScoreSaberLeaderboardPanel::HidePlatformControls()
    {
        if (!_platformVC) return;
        if (_platformVC->_loadingControl) _platformVC->_loadingControl->Hide();

        auto hideObj = [this](UnityEngine::GameObject* obj) {
            if (!obj || !obj->get_activeSelf()) return;
            obj->SetActive(false);
            _hiddenPlatformObjects.emplace_back(obj);
        };

        auto disableBehaviour = [this](UnityEngine::Behaviour* behaviour) {
            if (!behaviour || !behaviour->get_enabled()) return;
            behaviour->set_enabled(false);
            _disabledPlatformBehaviours.emplace_back(behaviour);
        };

        if (_platformVC->_scopeSegmentedControl) hideObj(_platformVC->_scopeSegmentedControl->get_gameObject());
        if (_platformVC->_leaderboardTableView) hideObj(_platformVC->_leaderboardTableView->get_gameObject());
        if (_platformVC->_levelStatsView) hideObj(_platformVC->_levelStatsView->get_gameObject());

        auto platformRoot = _platformVC->get_transform();
        if (auto headerPanel = platformRoot->Find("HeaderPanel"))
        {
            for (auto text : headerPanel->GetComponentsInChildren<TMPro::TMP_Text*>(true))
            {
                if (!text || text->get_transform()->IsChildOf(transform)) continue;
                auto content = text->get_text();
                if (content && EqualsIgnoreCaseTrimmed(static_cast<std::string>(content), "HIGHSCORES"))
                {
                    disableBehaviour(text);
                    break;
                }
            }

            if (auto bg = headerPanel->Find("BG"))
            {
                if (auto* image = bg->GetComponent<UnityEngine::UI::Graphic*>())
                {
                    disableBehaviour(image);
                }
            }
            else if (auto images = headerPanel->GetComponentsInChildren<HMUI::ImageView*>(true))
            {
                for (auto* image : images)
                {
                    if (!image || image->get_transform()->IsChildOf(transform)) continue;
                    if (image->GetComponentInParent<UnityEngine::UI::Selectable*>()) continue;
                    disableBehaviour(image);
                    break;
                }
            }
        }
        else
        {
            for (auto text : _platformVC->GetComponentsInChildren<TMPro::TMP_Text*>(true))
            {
                if (!text || text->get_transform()->IsChildOf(transform)) continue;
                auto content = text->get_text();
                if (content && EqualsIgnoreCaseTrimmed(static_cast<std::string>(content), "HIGHSCORES"))
                {
                    auto parent = text->get_transform()->get_parent();
                    if (parent && parent.ptr() != platformRoot.ptr())
                    {
                        hideObj(parent->get_gameObject());
                    }
                    break;
                }
            }
        }

        if (auto namedContainer = platformRoot->Find("Container"))
        {
            if (_platformVC->_leaderboardTableView && _platformVC->_leaderboardTableView->get_transform()->IsChildOf(namedContainer))
            {
                hideObj(namedContainer->get_gameObject());
            }
        }

        DisableNavigationBackdropRaycasts();
        ShiftExternalHeaderControls();
    }

    void ScoreSaberLeaderboardPanel::ShiftExternalHeaderControls()
    {
        if (!_platformVC) return;
        auto headerPanel = _platformVC->get_transform()->Find("HeaderPanel");
        if (!headerPanel) return;

        constexpr float BeatLeaderToggleOffsetX = -18.0f;
        int childCount = headerPanel->get_childCount();
        for (int i = 0; i < childCount; ++i)
        {
            auto child = headerPanel->GetChild(i);
            if (!child) continue;

            bool isTarget = child->get_name() == "QuestUICheckboxSetting";
            if (!isTarget)
            {
                if (auto* text = child->GetComponent<TMPro::TMP_Text*>())
                {
                    auto content = text->get_text();
                    if (content && EqualsIgnoreCaseTrimmed(static_cast<std::string>(content), "BeatLeader"))
                    {
                        isTarget = true;
                    }
                }
            }
            if (!isTarget) continue;

            auto* rect = child->GetComponent<UnityEngine::RectTransform*>();
            if (!rect) continue;

            bool alreadyShifted = false;
            for (const auto& entry : _shiftedHeaderRects)
            {
                if (entry.rect && entry.rect.ptr() == rect)
                {
                    alreadyShifted = true;
                    break;
                }
            }
            if (alreadyShifted) continue;

            auto originalPos = rect->get_anchoredPosition();
            _shiftedHeaderRects.push_back({rect, originalPos});
            rect->set_anchoredPosition({originalPos.x + BeatLeaderToggleOffsetX, originalPos.y});
        }
    }

    void ScoreSaberLeaderboardPanel::DisableNavigationBackdropRaycasts()
    {
        if (!_platformVC) return;
        if (auto* touchable = _platformVC->GetComponent<HMUI::Touchable*>())
        {
            if (touchable->get_raycastTarget())
            {
                touchable->set_raycastTarget(false);
                _disabledNavTouchables.emplace_back(touchable);
            }
        }

        if (auto navPanel = _platformVC->get_transform()->Find("LeaderboardNavigationButtonsPanel"))
        {
            for (auto vc : navPanel->GetComponentsInChildren<HMUI::ViewController*>(true))
            {
                if (!vc) continue;
                if (auto* touchable = vc->GetComponent<HMUI::Touchable*>())
                {
                    if (touchable->get_raycastTarget())
                    {
                        touchable->set_raycastTarget(false);
                        _disabledNavTouchables.emplace_back(touchable);
                    }
                }
            }
        }
    }

    void ScoreSaberLeaderboardPanel::RestorePlatformControls()
    {
        for (auto& entry : _shiftedHeaderRects)
        {
            if (entry.rect) entry.rect->set_anchoredPosition(entry.originalPosition);
        }
        _shiftedHeaderRects.clear();

        for (auto& touchable : _disabledNavTouchables)
        {
            if (touchable) touchable->set_raycastTarget(true);
        }
        _disabledNavTouchables.clear();

        for (auto& behaviour : _disabledPlatformBehaviours)
        {
            if (behaviour) behaviour->set_enabled(true);
        }
        _disabledPlatformBehaviours.clear();

        for (auto& obj : _hiddenPlatformObjects)
        {
            if (obj) obj->SetActive(true);
        }
        _hiddenPlatformObjects.clear();
    }

    void ScoreSaberLeaderboardPanel::OpenScoreDetails(const Data::ScoreMap& scoreMap)
    {
        if (!_scoreDetailView) return;
        _scoreDetailView->AllowReplayWatching(_allowReplayWatching);
        bool hasReplay = scoreMap.HasReplay() ||
                         (scoreMap.localRecord && _localPlayStore && _localPlayStore->HasReplay(scoreMap.localRecord.get()));
        bool hasStats = (scoreMap.localRecord && _localPlayStore && _localPlayStore->HasStats(scoreMap.localRecord.get())) ||
                        (scoreMap.score.id > 0 && scoreMap.score.hasReplay);

        std::function<void()> watchAction;
        if (hasReplay)
        {
            watchAction = [this, scoreMap]() { WatchReplay(scoreMap); };
        }

        ScoreDetails::ScoreDetailView::StatsLoader statsLoader;
        if (hasStats && _localPlayStore)
        {
            SafePtr<LocalPlays::Services::LocalPlayStore> storeSafe(_localPlayStore);
            Data::Score scoreCopy = scoreMap.score;
            auto localRecord = scoreMap.localRecord;
            statsLoader = [storeSafe, scoreCopy, localRecord]() -> std::optional<Core::Api::Generated::ScoreStatsResponse> {
                return storeSafe ? storeSafe->ResolveScoreStats(&scoreCopy, localRecord) : std::nullopt;
            };
        }

        _scoreDetailView->Show();
        _scoreDetailView->SetScoreInfo(scoreMap.score, _ranked, scoreMap.accuracy, std::move(watchAction), _replayDownloading, std::move(statsLoader));
    }

    void ScoreSaberLeaderboardPanel::OpenPlayerProfile(const std::string& playerId)
    {
        if (playerId.empty()) return;
        if (!_profileModal)
        {
            _profileModal = Players::Profile::ProfileDetailView::Create(transform);
            if (_profileModal)
            {
                _profileScoresToken = _profileModal->ScoresSelected.Add([this](const std::string& id) {
                    if (_menuNavigator) _menuNavigator->ShowPlayerProfile(id, Data::PlayerPlaysTab::Recent);
                });
            }
        }
        if (_profileModal)
        {
            _profileModal->Show();
            _profileModal->ShowProfile(playerId);
        }
    }

    void ScoreSaberLeaderboardPanel::WatchReplay(const Data::ScoreMap& scoreMap)
    {
        if (!_allowReplayWatching || _replayDownloading) return;
        auto* container = BSML::Helpers::GetDiContainer();
        auto* replayLoader = container ? container->TryResolve<ScoreSaber::ReplaySystem::ReplayLoader*>() : nullptr;
        if (!replayLoader) return;

        bool localAvailable = (scoreMap.localRecord && _localPlayStore && _localPlayStore->HasReplay(scoreMap.localRecord.get())) || scoreMap.hasLocalReplay;
        _replayDownloading = true;
        if (_panelView) _panelView->SetPromptInfo(localAvailable ? "Loading replay..." : "Downloading replay...", true);
        if (_scoreDetailView) _scoreDetailView->SetReplayDownloading(true);

        SafePtrUnity<ScoreSaberLeaderboardPanel> self(this);
        SafePtr<ScoreSaber::ReplaySystem::ReplayLoader> loaderSafe(replayLoader);
        SafePtr<GlobalNamespace::BeatmapLevel> beatmapLevelSafe(scoreMap.parent.beatmapLevel);
        auto beatmapKey = scoreMap.parent.beatmapKey;
        Data::Score scoreCopy = scoreMap.score;
        replayLoader->GetReplayData(
            scoreMap.parent.beatmapLevel,
            beatmapKey,
            scoreMap.parent.leaderboard.id,
            scoreMap.replayFileName,
            scoreCopy,
            [self, loaderSafe, beatmapLevelSafe, beatmapKey](ScoreSaber::ReplaySystem::ReplayLoadResult result) {
                Utils::Async::Main([self, loaderSafe, beatmapLevelSafe, beatmapKey, result]() {
                    if (!self) return;
                    self->_replayDownloading = false;
                    if (self->_scoreDetailView) self->_scoreDetailView->SetReplayDownloading(false);
                    if (result != ScoreSaber::ReplaySystem::ReplayLoadResult::Loaded)
                    {
                        std::string error = result == ScoreSaber::ReplaySystem::ReplayLoadResult::UnsupportedLegacy
                            ? "Legacy replays are not supported on Quest"
                            : "Failed to download replay";
                        if (self->_panelView) self->_panelView->SetPromptError(error, false, 3.0f);
                        return;
                    }
                    if (self->_scoreDetailView) self->_scoreDetailView->Hide();
                    if (loaderSafe && beatmapLevelSafe)
                    {
                        loaderSafe->StartReplay(beatmapLevelSafe.ptr(), beatmapKey);
                    }
                    if (self->_panelView) self->_panelView->SetPromptSuccess("Replay Started!", false, 1.0f);
                });
            },
            scoreMap.localRecord,
            scoreMap.parent.leaderboard);
    }

    std::string ScoreSaberLeaderboardPanel::FormatStatusChip(const Data::LeaderboardScreenState& state) const
    {
        if (state.status == Data::LeaderboardScreenStatus::Loading)
        {
            return "";
        }
        if (!state.leaderboard.has_value() || !state.leaderboard->leaderboardMap.has_value())
        {
            return state.status == Data::LeaderboardScreenStatus::Error ? "UNAVAILABLE" : "UNRANKED";
        }
        const auto& details = state.leaderboard->leaderboardMap->leaderboardInfo.leaderboard;
        switch (details.status)
        {
            case Data::LeaderboardStatus::Ranked:
                return "RANKED";
            case Data::LeaderboardStatus::Qualified:
                return "QUALIFIED";
            case Data::LeaderboardStatus::Loved:
                return "LOVED";
            default:
                return "UNRANKED";
        }
    }

    std::string ScoreSaberLeaderboardPanel::FormatErrorTitle(const Data::LeaderboardScreenState& state)
    {
        switch (state.status)
        {
            case Data::LeaderboardScreenStatus::Empty:
                if (state.viewingPlayerPlays && state.hasFilteredOutPlays) return "No matching plays";
                if (state.viewingPlayerPlays) return "No plays yet";
                return "No scores";
            case Data::LeaderboardScreenStatus::NoLeaderboard: return "No leaderboard yet";
            case Data::LeaderboardScreenStatus::NoPlayerScore: return "No score yet";
            default: return "ScoreSaber unavailable";
        }
    }

    bool ScoreSaberLeaderboardPanel::HasAuthenticatedGameSession() const
    {
        return _gameSessionService &&
               _gameSessionService->HasAuthenticatedSession() &&
               _gameSessionService->GetStatus() == Players::Services::GameSessionService::LoginStatus::Success;
    }

    void ScoreSaberLeaderboardPanel::RefreshTournamentActionVisibility()
    {
        if (!HasAuthenticatedGameSession() || !_competeDirectoryService)
        {
            _hasActiveTournaments = false;
            CancelTournamentActionRefresh();
            return;
        }

        CancelTournamentActionRefresh();
        auto cts = std::make_shared<Live::CancellationSource>();
        _tournamentRefreshCts = cts;
        auto token = cts->Token();

        SafePtrUnity<ScoreSaberLeaderboardPanel> self(this);
        SafePtr<Live::Compete::Services::CompeteDirectoryService> directory(_competeDirectoryService);

        Utils::Async::Run([self, directory, cts, token]() {
            bool hasActive = false;
            bool canceled = false;
            try
            {
                if (directory)
                {
                    hasActive = !directory->GetActiveTournaments(token).empty();
                }
            }
            catch (const Live::OperationCanceledException&)
            {
                canceled = true;
            }
            catch (const std::exception& ex)
            {
                INFO("Failed to refresh live tournament availability: {}", ex.what());
                hasActive = false;
            }

            Utils::Async::Main([self, cts, token, hasActive, canceled]() {
                if (!self || self->_tournamentRefreshCts != cts) return;
                if (!canceled && !token.IsCancellationRequested())
                {
                    self->_hasActiveTournaments = hasActive;
                }
                self->_tournamentRefreshCts.reset();
            });
        });
    }

    void ScoreSaberLeaderboardPanel::CancelTournamentActionRefresh()
    {
        if (_tournamentRefreshCts)
        {
            _tournamentRefreshCts->Cancel();
            _tournamentRefreshCts.reset();
        }
    }

    void ScoreSaberLeaderboardPanel::OnDestroy()
    {
        CancelTournamentActionRefresh();
        if (_gameSessionService && _loginStatusToken != 0)
        {
            _gameSessionService->RemoveLoginStatusChangedHandler(_loginStatusToken);
            _loginStatusToken = 0;
        }
        if (_realms && _realmChangedToken != 0)
        {
            _realms->Changed.Remove(_realmChangedToken);
            _realmChangedToken = 0;
        }
        if (_panelView)
        {
            _panelView->MenuSelected.Remove(_menuToken);
            _panelView->ProfileSelected.Remove(_panelProfileToken);
            _panelView->GlobalRankSelected.Remove(_panelGlobalRankToken);
            _panelView->CountryRankSelected.Remove(_panelCountryRankToken);
            _panelView->SignInSelected.Remove(_panelSignInToken);
            _panelView->RetrySelected.Remove(_panelRetryToken);
        }
        if (_leaderboardMenu)
        {
            _leaderboardMenu->ProfileSelected.Remove(_menuProfileToken);
            _leaderboardMenu->RankingsSelected.Remove(_menuRankingsToken);
            _leaderboardMenu->CompeteSelected.Remove(_menuCompeteToken);
            _leaderboardMenu->SettingsSelected.Remove(_menuSettingsToken);
            _leaderboardMenu->AboutSelected.Remove(_menuAboutToken);
        }
        if (_scoreDetailView)
        {
            _scoreDetailView->ShowProfile.Remove(_scoreDetailProfileToken);
            _scoreDetailView->Dispose();
        }
        if (_settingsModal)
        {
            _settingsModal->SignInRequested.Remove(_settingsSignInToken);
        }
    }
}
