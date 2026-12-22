#pragma once
#include <beatsaber-hook/shared/stringw.hpp>

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Players/Domain/GlobalPlayerScope.hpp"
#include "Features/Players/Domain/Player.hpp"
#include "Features/Players/Profile/ProfileDetailView.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/GlobalPlayerQueryService.hpp"
#include "Features/Realms/RealmSelection.hpp"
#include "Features/Realms/RealmSwitcher.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ModalView.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <HMUI/TableView.hpp>
#include <HMUI/TextSegmentedControl.hpp>
#include <HMUI/ViewController.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UI/Button.hpp>
#include <bsml/shared/BSML/Components/CustomCellListTableData.hpp>
#include <bsml/shared/BSML/Components/Keyboard/ModalKeyboard.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::UI::ViewControllers, GlobalViewController, HMUI::ViewController) {
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GlobalPlayerQueryService*, _globalPlayerQueryService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Services::GameSessionService*, _gameSessionService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Presentation::UIAnimator*, _animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Realms::RealmSelection*, _realms);

    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Realms::RealmSwitcher*, _realmSwitcher);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ModalView*, _faqModal);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ModalKeyboard*, _searchKeyboard);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Presentation::BSML::ScoreSaberButton*, _searchButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Core::Presentation::BSML::ScoreSaberButton*, _clearSearchButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TextSegmentedControl*, _filterSegments);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _columnHeader);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::CustomCellListTableData*, _rankingsList);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _previousPageButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::UI::Button*, _nextPageButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _listContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _loadingContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _messageContainer);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _messageText);

    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Players::Profile::ProfileDetailView*, _profileDetailView);
    DECLARE_INSTANCE_FIELD_PRIVATE(ScoreSaber::Features::Leaderboards::UI::RecycledRowTableSource*, _tableSource);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TableView*, _tableView);

    DECLARE_INJECT_METHOD(void, Construct,
                          ScoreSaber::Features::Players::Services::GlobalPlayerQueryService* globalPlayerQueryService,
                          ScoreSaber::Features::Players::Services::GameSessionService* gameSessionService,
                          ScoreSaber::Core::Configuration::SettingsService* settings,
                          ScoreSaber::Core::Presentation::ScoreSaberUIMaterials* materials,
                          ScoreSaber::Core::Presentation::RemoteImageService* remoteImageService,
                          ScoreSaber::Core::Presentation::UIAnimator* animator,
                          ScoreSaber::Features::Realms::RealmSelection* realms);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidDeactivate, &HMUI::ViewController::DidDeactivate, bool removedFromHierarchy, bool screenSystemDisabling);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);

    DECLARE_INSTANCE_METHOD(void, FilterSelected, HMUI::SegmentedControl* control, int index);
    DECLARE_INSTANCE_METHOD(StringW, get_searchQuery);
    DECLARE_INSTANCE_METHOD(void, set_searchQuery, StringW value);
    DECLARE_INSTANCE_METHOD(void, OpenSearch);
    DECLARE_INSTANCE_METHOD(void, SearchEntered, StringW value);
    DECLARE_INSTANCE_METHOD(void, ClearSearch);
    DECLARE_INSTANCE_METHOD(void, ShowFaq);
    DECLARE_INSTANCE_METHOD(void, DismissFaq);
    DECLARE_INSTANCE_METHOD(void, MoreInfoClicked);
    DECLARE_INSTANCE_METHOD(void, PreviousPage);
    DECLARE_INSTANCE_METHOD(void, NextPage);
    DECLARE_CTOR(ctor);

  public:
    ScoreSaber::Utils::Event<const std::string&> PlayerScoresSelected;

    void Prepare(ScoreSaber::Data::GlobalPlayerScope scope, int page = 1);

  private:
    enum class ListStatus { Loading, Loaded, Empty, Error };

    struct RankedPlayer
    {
        ScoreSaber::Data::Player player;
        std::string rankText;
    };

    void SelectScope(ScoreSaber::Data::GlobalPlayerScope scope);
    void ApplyScope();
    void ApplySearch(std::string value);
    void UpdateSearchUi();
    void SetStatus(ListStatus status);
    bool CanMove(int delta) const;
    void MovePage(int delta);
    void Refresh(UnityEngine::Vector2 revealFrom);
    void HandleRealmChanged();
    void ShowProfile(const std::string& playerId);
    ScoreSaber::Data::GlobalPlayerScope LocationScope() const;
    static std::string FormatRank(const ScoreSaber::Data::GlobalPlayerPage& page, int index, int globalRank);

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::vector<RankedPlayer> _items;
    ScoreSaber::Data::GlobalPlayerScope _scope = ScoreSaber::Data::GlobalPlayerScope::Global;
    ListStatus _status = ListStatus::Loading;
    std::string _searchQuery;
    int _page = 1;
    int _totalPages = 1;
    uint64_t _refreshGen = 0;
    uint64_t _scoresSelectedToken = 0;
    uint64_t _realmChangedToken = 0;
    bool _pendingRefresh = false;
};
