#include "Features/Leaderboards/Services/LeaderboardScreenSession.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Leaderboards/UI/ScoreSaberLeaderboardView.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>

#include <algorithm>
#include <cctype>

using namespace GlobalNamespace;

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::Services, LeaderboardScreenSession);

namespace ScoreSaber::Features::Leaderboards::Services
{
    namespace
    {
        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }
    }

    void LeaderboardScreenSession::ctor(
        LeaderboardScreenLoader* leaderboardLoader,
        LocalPlays::Services::LocalPlayStore* localPlayStore,
        Realms::RealmSelection* realms)
    {
        INVOKE_CTOR();
        _leaderboardLoader = leaderboardLoader;
        _localPlayStore = localPlayStore;
        _realms = realms;
        Reset();
        if (_localPlayStore)
        {
            SafePtr<LeaderboardScreenSession> self(this);
            _playSavedToken = _localPlayStore->PlaySaved.Add([self](std::shared_ptr<LocalPlays::Domain::LocalPlayRecord> record) {
                if (self)
                {
                    self->HandleLocalPlaySaved(record);
                }
            });
        }
        if (_realms)
        {
            SafePtr<LeaderboardScreenSession> self(this);
            _realmChangedToken = _realms->Changed.Add([self]() {
                if (self)
                {
                    self->HandleRealmChanged();
                }
            });
        }
    }

    void LeaderboardScreenSession::Dispose()
    {
        if (_localPlayStore && _playSavedToken != 0)
        {
            _localPlayStore->PlaySaved.Remove(_playSavedToken);
            _playSavedToken = 0;
        }
        if (_realms && _realmChangedToken != 0)
        {
            _realms->Changed.Remove(_realmChangedToken);
            _realmChangedToken = 0;
        }
    }

    void LeaderboardScreenSession::Reset()
    {
        _page = 1;
        _scope = PlatformLeaderboardsModel::ScoresScope::Global;
        _filterAroundCountry = false;
        _viewingPlayerPlays = false;
        _playerPlaysOptions = Data::PlayerPlaysViewOptions::Default();
        _currentRefreshId = -1;
        _lastLevelId.clear();
        _lastDifficulty = -1;
        _lastDifficultyRating = 0;
        _lastCharacteristic.clear();
        if (_leaderboardLoader)
        {
            _leaderboardLoader->InvalidatePlayerPlaysCache();
        }
    }

    void LeaderboardScreenSession::SetBeatmap(BeatmapKey beatmapKey)
    {
        if (!ScoreSaber::Utils::ScoreSaberBeatmapKey::IsSupported(beatmapKey))
        {
            ClearBeatmap();
            return;
        }

        std::string levelId = beatmapKey.levelId ? static_cast<std::string>(beatmapKey.levelId) : "";
        int diff = static_cast<int>(beatmapKey.difficulty);
        std::string ch = beatmapKey.beatmapCharacteristic && beatmapKey.beatmapCharacteristic->serializedName
            ? static_cast<std::string>(beatmapKey.beatmapCharacteristic->serializedName)
            : "";

        bool changed = levelId != _lastLevelId || diff != _lastDifficulty || ch != _lastCharacteristic;
        _lastLevelId = std::move(levelId);
        _lastDifficulty = diff;
        _lastDifficultyRating = ScoreSaber::Utils::ScoreSaberBeatmapKey::ToDifficultyRating(beatmapKey);
        _lastCharacteristic = std::move(ch);
        if (changed && _leaderboardLoader)
        {
            _leaderboardLoader->InvalidatePlayerPlaysCache();
        }

        RefreshFromFirstPage();
    }

    void LeaderboardScreenSession::ClearBeatmap()
    {
        _lastLevelId.clear();
        _lastDifficulty = -1;
        _lastDifficultyRating = 0;
        _lastCharacteristic.clear();
        if (_leaderboardLoader)
        {
            _leaderboardLoader->InvalidatePlayerPlaysCache();
        }
        _page = 1;
    }

    void LeaderboardScreenSession::SelectScope(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry)
    {
        _scope = scope;
        _filterAroundCountry = filterAroundCountry;
        RefreshFromFirstPage();
    }

    void LeaderboardScreenSession::TogglePlayerPlays()
    {
        if (_scope != PlatformLeaderboardsModel::ScoresScope::AroundPlayer || _filterAroundCountry)
        {
            return;
        }

        _viewingPlayerPlays = !_viewingPlayerPlays;
        if (_viewingPlayerPlays && _leaderboardLoader)
        {
            _leaderboardLoader->InvalidatePlayerPlaysCache();
        }
        _page = 1;
    }

    void LeaderboardScreenSession::TogglePlayerPlaysSort(Data::PlayerPlaysSortField field)
    {
        bool descending = _playerPlaysOptions.sortField == field ? !_playerPlaysOptions.sortDescending : true;
        _playerPlaysOptions.sortField = field;
        _playerPlaysOptions.sortDescending = descending;
        if (IsViewingPlayerPlays())
        {
            _page = 1;
        }
    }

    void LeaderboardScreenSession::SetPlayerPlaysFilter(Data::PlayerPlaysFilter filter)
    {
        if (_playerPlaysOptions.filter == filter)
        {
            return;
        }
        _playerPlaysOptions.filter = filter;
        if (IsViewingPlayerPlays())
        {
            _page = 1;
        }
    }

    void LeaderboardScreenSession::RefreshFromFirstPage()
    {
        if (_leaderboardLoader)
        {
            _leaderboardLoader->InvalidatePlayerPlaysCache();
        }
        _page = 1;
    }

    void LeaderboardScreenSession::PageUp()
    {
        if (_page <= 1)
        {
            return;
        }

        _page--;
    }

    void LeaderboardScreenSession::PageDown()
    {
        _page++;
    }

    int LeaderboardScreenSession::Page()
    {
        return _page;
    }

    bool LeaderboardScreenSession::FilterAroundCountry()
    {
        return _filterAroundCountry;
    }

    bool LeaderboardScreenSession::ViewingPlayerPlays() const
    {
        return _viewingPlayerPlays;
    }

    bool LeaderboardScreenSession::IsViewingPlayerPlays() const
    {
        return _scope == PlatformLeaderboardsModel::ScoresScope::AroundPlayer && !_filterAroundCountry && _viewingPlayerPlays;
    }

    int LeaderboardScreenSession::BeginRefresh(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry)
    {
        _scope = scope;
        _filterAroundCountry = filterAroundCountry;
        _currentRefreshId = _currentRefreshId + 1;
        return _currentRefreshId;
    }

    bool LeaderboardScreenSession::IsCurrentRefresh(int refreshId)
    {
        return _currentRefreshId == refreshId;
    }

    bool LeaderboardScreenSession::CanPageScope(PlatformLeaderboardsModel::ScoresScope scope, bool filterAroundCountry) const
    {
        if (scope == PlatformLeaderboardsModel::ScoresScope::AroundPlayer && !filterAroundCountry && _viewingPlayerPlays)
        {
            return true;
        }
        return _leaderboardLoader->CanPageScope(scope, filterAroundCountry);
    }

    void LeaderboardScreenSession::HandleLocalPlaySaved(const std::shared_ptr<LocalPlays::Domain::LocalPlayRecord>& record)
    {
        if (!record)
        {
            return;
        }

        SafePtr<LeaderboardScreenSession> self(this);
        Utils::Async::Main([self, record]() {
            if (!self)
            {
                return;
            }

            if (self->_leaderboardLoader)
            {
                self->_leaderboardLoader->InvalidatePlayerPlaysCache();
            }

            if (!self->IsViewingPlayerPlays() || self->_lastLevelId.empty())
            {
                return;
            }

            std::string currentHash = self->_lastLevelId;
            constexpr std::string_view CustomPrefix = "custom_level_";
            if (currentHash.rfind(CustomPrefix, 0) == 0)
            {
                currentHash = currentHash.substr(CustomPrefix.size());
            }
            int currentDiff = self->_lastDifficultyRating;
            std::string currentGameMode = "Solo" + self->_lastCharacteristic;

            if (EqualsIgnoreCase(currentHash, record->songHash) &&
                currentDiff == record->difficulty &&
                EqualsIgnoreCase(currentGameMode, record->gameMode))
            {
                self->RefreshFromFirstPage();
                ScoreSaber::UI::Other::ScoreSaberLeaderboardView::RefreshLeaderboard();
            }
        });
    }

    void LeaderboardScreenSession::HandleRealmChanged()
    {
        RefreshFromFirstPage();
        ScoreSaber::UI::Other::ScoreSaberLeaderboardView::RefreshLeaderboard();
    }
}
