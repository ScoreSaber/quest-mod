#include "Features/MainMenu/ScoreSaberMenuNavigator.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Features/Players/Services/GlobalPlayerQueryService.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapLevelPack.hpp>
#include <GlobalNamespace/LevelSelectionFlowCoordinator.hpp>
#include <GlobalNamespace/PlayerData.hpp>
#include <HMUI/ViewController.hpp>
#include <System/Nullable_1.hpp>
#include <bsml/shared/BSML/MainThreadScheduler.hpp>
#include <songcore/shared/SongCore.hpp>

DEFINE_TYPE(ScoreSaber::Features::MainMenu, ScoreSaberMenuNavigator);

namespace ScoreSaber::Features::MainMenu
{
    void ScoreSaberMenuNavigator::ctor(
        GlobalNamespace::MainFlowCoordinator* mainFlowCoordinator,
        GlobalNamespace::SoloFreePlayFlowCoordinator* soloFreePlayFlowCoordinator,
        GlobalNamespace::LevelFilteringNavigationController* levelFilteringNavigationController,
        GlobalNamespace::LevelCollectionNavigationController* levelCollectionNavigationController,
        GlobalNamespace::PlayerDataModel* playerDataModel,
        GlobalNamespace::BeatmapLevelsModel* beatmapLevelsModel,
        ScoreSaber::UI::FlowCoordinators::ScoreSaberFlowCoordinator* scoreSaberFlowCoordinator,
        MainFlow::PlayerProfile::PlayerProfileFlowCoordinator* playerProfileFlowCoordinator,
        MainFlow::About::AboutFlowCoordinator* aboutFlowCoordinator,
        Live::Compete::UI::FlowCoordinators::CompeteFlowCoordinator* competeFlowCoordinator)
    {
        INVOKE_CTOR();
        _mainFlowCoordinator = mainFlowCoordinator;
        _soloFreePlayFlowCoordinator = soloFreePlayFlowCoordinator;
        _levelFilteringNavigationController = levelFilteringNavigationController;
        _levelCollectionNavigationController = levelCollectionNavigationController;
        _playerDataModel = playerDataModel;
        _beatmapLevelsModel = beatmapLevelsModel;
        _scoreSaberFlowCoordinator = scoreSaberFlowCoordinator;
        _playerProfileFlowCoordinator = playerProfileFlowCoordinator;
        _aboutFlowCoordinator = aboutFlowCoordinator;
        _competeFlowCoordinator = competeFlowCoordinator;

        if (_competeFlowCoordinator)
        {
            _competeFinishToken = _competeFlowCoordinator->DidFinishEvent.Add([this]() { CompeteFlowDidFinish(); });
        }
        if (_playerProfileFlowCoordinator)
        {
            _profileMapToken = _playerProfileFlowCoordinator->MapSelected.Add([this](GlobalNamespace::BeatmapLevel* level, GlobalNamespace::BeatmapKey key) {
                ShowMap(level, key);
            });
            _profileRankingsToken = _playerProfileFlowCoordinator->RankingsSelected.Add([this]() {
                ShowMain();
            });
        }
        if (_scoreSaberFlowCoordinator)
        {
            _rankingsScoresToken = _scoreSaberFlowCoordinator->PlayerScoresSelected.Add([this](const std::string& playerId) {
                ShowPlayerProfile(playerId, Data::PlayerPlaysTab::Recent);
            });
        }
    }

    void ScoreSaberMenuNavigator::Dispose()
    {
        ++_selectGen;
        if (_competeFlowCoordinator && _competeFinishToken != 0)
        {
            _competeFlowCoordinator->DidFinishEvent.Remove(_competeFinishToken);
            _competeFinishToken = 0;
        }
        if (_playerProfileFlowCoordinator)
        {
            if (_profileMapToken != 0)
            {
                _playerProfileFlowCoordinator->MapSelected.Remove(_profileMapToken);
                _profileMapToken = 0;
            }
            if (_profileRankingsToken != 0)
            {
                _playerProfileFlowCoordinator->RankingsSelected.Remove(_profileRankingsToken);
                _profileRankingsToken = 0;
            }
        }
        if (_scoreSaberFlowCoordinator && _rankingsScoresToken != 0)
        {
            _scoreSaberFlowCoordinator->PlayerScoresSelected.Remove(_rankingsScoresToken);
            _rankingsScoresToken = 0;
        }
    }

    void ScoreSaberMenuNavigator::ShowMain()
    {
        ShowRankings(Data::GlobalPlayerScope::Global);
    }

    void ScoreSaberMenuNavigator::ShowGlobalAroundPlayer()
    {
        ShowRankings(Data::GlobalPlayerScope::AroundPlayer);
    }

    void ScoreSaberMenuNavigator::ShowCountryAroundPlayer(int countryRank)
    {
        int page = countryRank > 0 ? (countryRank - 1) / Players::Services::GlobalPlayerQueryService::PageSize + 1 : 1;
        ShowRankings(Data::GlobalPlayerScope::Country, page);
    }

    void ScoreSaberMenuNavigator::ShowRankings(Data::GlobalPlayerScope scope, int page)
    {
        if (!_scoreSaberFlowCoordinator || !_mainFlowCoordinator) return;
        _scoreSaberFlowCoordinator->Prepare(scope, page);
        if (IsInFlowHierarchy(_mainFlowCoordinator, _scoreSaberFlowCoordinator))
        {
            DismissChildFlowCoordinators(_scoreSaberFlowCoordinator);
            return;
        }

        auto* activeFlow = DeepestChildFlowCoordinator(_mainFlowCoordinator);
        if (!activeFlow || activeFlow == _scoreSaberFlowCoordinator) return;

        _scoreSaberFlowCoordinator->SetPresentingFlowCoordinator(activeFlow);
        activeFlow->PresentFlowCoordinator(_scoreSaberFlowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false, false);
    }

    void ScoreSaberMenuNavigator::ShowMyProfile()
    {
        ShowPlayerProfile("", Data::PlayerPlaysTab::Top);
    }

    void ScoreSaberMenuNavigator::ShowPlayerProfile(const std::string& playerId, Data::PlayerPlaysTab initialTab)
    {
        if (!_playerProfileFlowCoordinator || !_mainFlowCoordinator) return;
        _playerProfileFlowCoordinator->Prepare(playerId, initialTab);
        if (IsInFlowHierarchy(_mainFlowCoordinator, _playerProfileFlowCoordinator))
        {
            DismissChildFlowCoordinators(_playerProfileFlowCoordinator);
            return;
        }

        auto* activeFlow = DeepestChildFlowCoordinator(_mainFlowCoordinator);
        if (!activeFlow || activeFlow == _playerProfileFlowCoordinator) return;

        _playerProfileFlowCoordinator->SetPresentingFlowCoordinator(activeFlow);
        activeFlow->PresentFlowCoordinator(_playerProfileFlowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false, false);
    }

    void ScoreSaberMenuNavigator::ShowAbout()
    {
        if (!_aboutFlowCoordinator || !_mainFlowCoordinator) return;
        if (IsInFlowHierarchy(_mainFlowCoordinator, _aboutFlowCoordinator))
        {
            DismissChildFlowCoordinators(_aboutFlowCoordinator);
            return;
        }

        auto* activeFlow = DeepestChildFlowCoordinator(_mainFlowCoordinator);
        if (!activeFlow || activeFlow == _aboutFlowCoordinator) return;

        _aboutFlowCoordinator->SetPresentingFlowCoordinator(activeFlow);
        activeFlow->PresentFlowCoordinator(_aboutFlowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false, false);
    }

    void ScoreSaberMenuNavigator::ShowCompete()
    {
        if (_competePresenter || !_competeFlowCoordinator || !_mainFlowCoordinator) return;
        if (IsInFlowHierarchy(_mainFlowCoordinator, _competeFlowCoordinator)) return;

        _competePresenter = DeepestChildFlowCoordinator(_mainFlowCoordinator);
        if (!_competePresenter || _competePresenter == _competeFlowCoordinator)
        {
            _competePresenter = nullptr;
            return;
        }
        _competePresenter->PresentFlowCoordinator(_competeFlowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false, false);
    }

    void ScoreSaberMenuNavigator::ApplyLastSelectedDifficulty(
        GlobalNamespace::BeatmapDifficulty difficulty,
        GlobalNamespace::BeatmapCharacteristicSO* characteristic)
    {
        if (_playerDataModel && _playerDataModel->playerData)
        {
            _playerDataModel->playerData->SetLastSelectedBeatmapDifficulty(difficulty);
            if (characteristic)
            {
                _playerDataModel->playerData->SetLastSelectedBeatmapCharacteristic(characteristic);
            }
        }
    }

    bool ScoreSaberMenuNavigator::IsLevelSelected(GlobalNamespace::BeatmapLevel* level) const
    {
        if (!level || !level->levelID || !_levelCollectionNavigationController) return false;
        auto* current = _levelCollectionNavigationController->get_beatmapLevel();
        if (!current || !current->levelID) return false;
        return static_cast<std::string>(current->levelID) == static_cast<std::string>(level->levelID);
    }

    void ScoreSaberMenuNavigator::ShowMap(GlobalNamespace::BeatmapLevel* level, GlobalNamespace::BeatmapKey key)
    {
        if (!level || !_mainFlowCoordinator || !_soloFreePlayFlowCoordinator) return;

        ApplyLastSelectedDifficulty(key.difficulty, key.beatmapCharacteristic.ptr());

        bool isCustom = Utils::ScoreSaberBeatmapKey::IsCustomLevel(key);
        auto category = isCustom
            ? GlobalNamespace::SelectLevelCategoryViewController::LevelCategory::CustomSongs
            : GlobalNamespace::SelectLevelCategoryViewController::LevelCategory::MusicPacks;

        GlobalNamespace::BeatmapLevelPack* pack = _beatmapLevelsModel ? _beatmapLevelsModel->GetLevelPackForLevelId(level->levelID) : nullptr;
        if (!pack && isCustom)
        {
            pack = SongCore::API::Loading::GetCustomLevelPack();
        }
        StringW packId = pack ? pack->packID : nullptr;

        if (IsInFlowHierarchy(_mainFlowCoordinator, _soloFreePlayFlowCoordinator))
        {
            DismissChildFlowCoordinators(_soloFreePlayFlowCoordinator);
            SelectLevelInActiveSolo(category, packId, level, false);
            if (!IsLevelSelected(level))
            {
                SelectLevelInActiveSolo(category, packId, level, true);
            }
            ScheduleDeferredMapSelection(category, packId, level, key);
            return;
        }

        System::Nullable_1<GlobalNamespace::SelectLevelCategoryViewController::LevelCategory> nullableCategory;
        nullableCategory.value = category;
        nullableCategory.hasValue = true;
        auto* state = GlobalNamespace::LevelSelectionFlowCoordinator::State::New_ctor(nullableCategory, pack, byref(key), level);

        DismissChildFlowCoordinators(_mainFlowCoordinator);
        _soloFreePlayFlowCoordinator->Setup(state);
        _mainFlowCoordinator->PresentFlowCoordinator(_soloFreePlayFlowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, true, false);
        ScheduleDeferredMapSelection(category, packId, level, key);
    }

    void ScoreSaberMenuNavigator::SelectLevelInActiveSolo(
        GlobalNamespace::SelectLevelCategoryViewController::LevelCategory category,
        StringW packId,
        GlobalNamespace::BeatmapLevel* level,
        bool forceRefreshPack)
    {
        if (_levelFilteringNavigationController)
        {
            bool categoryChanged = _levelFilteringNavigationController->get_selectedLevelCategory() != category;
            auto* currentPack = _levelFilteringNavigationController->get_selectedBeatmapLevelPack();
            std::string currentPackId = (currentPack && currentPack->packID) ? static_cast<std::string>(currentPack->packID) : "";
            std::string targetPackId = packId ? static_cast<std::string>(packId) : "";
            bool packChanged = !targetPackId.empty() && currentPackId != targetPackId;

            if (categoryChanged || packChanged || forceRefreshPack)
            {
                _levelFilteringNavigationController->_levelPackIdToBeSelectedAfterPresent = packId;
                auto categoryController = _levelFilteringNavigationController->_selectLevelCategoryViewController;
                auto enabledCategories = _levelFilteringNavigationController->_enabledLevelCategories;
                if (categoryController && enabledCategories)
                {
                    categoryController->Setup(category, enabledCategories);
                }
                _levelFilteringNavigationController->UpdateSecondChildControllerContent(category);
            }
        }

        if (_levelCollectionNavigationController)
        {
            _levelCollectionNavigationController->SelectLevel(level);
        }
    }

    void ScoreSaberMenuNavigator::ScheduleDeferredMapSelection(
        GlobalNamespace::SelectLevelCategoryViewController::LevelCategory category,
        StringW packId,
        GlobalNamespace::BeatmapLevel* level,
        GlobalNamespace::BeatmapKey key)
    {
        uint64_t gen = ++_selectGen;
        std::string packIdStr = packId ? static_cast<std::string>(packId) : "";
        GlobalNamespace::BeatmapDifficulty difficulty = key.difficulty;
        SafePtrUnity<GlobalNamespace::BeatmapCharacteristicSO> characteristicSafe(key.beatmapCharacteristic.ptr());
        SafePtr<ScoreSaberMenuNavigator> self(this);
        SafePtr<GlobalNamespace::BeatmapLevel> levelSafe(level);

        auto reapplyIfReverted = [self, gen, category, packIdStr, levelSafe, difficulty, characteristicSafe]() {
            if (!self || self->_selectGen != gen || !levelSafe) return;
            if (!self->IsInFlowHierarchy(self->_mainFlowCoordinator, self->_soloFreePlayFlowCoordinator)) return;
            if (self->IsLevelSelected(levelSafe.ptr())) return;

            self->ApplyLastSelectedDifficulty(difficulty, characteristicSafe ? characteristicSafe.ptr() : nullptr);
            StringW packW = packIdStr.empty() ? nullptr : StringW(packIdStr);
            self->SelectLevelInActiveSolo(category, packW, levelSafe.ptr(), false);
            if (!self->IsLevelSelected(levelSafe.ptr()))
            {
                self->SelectLevelInActiveSolo(category, packW, levelSafe.ptr(), true);
            }
        };

        BSML::MainThreadScheduler::ScheduleUntil(
            [self, gen]() {
                if (!self || self->_selectGen != gen) return true;
                auto* filtering = self->_levelFilteringNavigationController;
                auto* collection = self->_levelCollectionNavigationController;
                if (!filtering || !collection) return true;
                return filtering->_cancellationTokenSource == nullptr &&
                       filtering->get_isActiveAndEnabled() &&
                       collection->get_isActivated();
            },
            [reapplyIfReverted]() {
                reapplyIfReverted();
                BSML::MainThreadScheduler::ScheduleNextFrame(reapplyIfReverted);
            });
    }

    void ScoreSaberMenuNavigator::CompeteFlowDidFinish()
    {
        if (!_competePresenter || !_competeFlowCoordinator) return;
        auto* presenter = _competePresenter;
        _competePresenter = nullptr;
        presenter->DismissFlowCoordinator(_competeFlowCoordinator, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
    }

    bool ScoreSaberMenuNavigator::IsInFlowHierarchy(HMUI::FlowCoordinator* root, HMUI::FlowCoordinator* target)
    {
        auto* current = root;
        while (current)
        {
            if (current == target) return true;
            auto child = current->get_childFlowCoordinator();
            if (!child || child.ptr() == current) break;
            current = child.ptr();
        }
        return false;
    }

    void ScoreSaberMenuNavigator::DismissChildFlowCoordinators(HMUI::FlowCoordinator* root)
    {
        while (root)
        {
            auto* parent = root;
            auto child = parent->get_childFlowCoordinator();
            if (!child || child.ptr() == parent) return;

            while (child->get_childFlowCoordinator() && child->get_childFlowCoordinator().ptr() != child.ptr())
            {
                parent = child.ptr();
                child = child->get_childFlowCoordinator();
            }

            if (child.ptr() == _competeFlowCoordinator)
            {
                _competePresenter = nullptr;
            }
            parent->DismissFlowCoordinator(child.ptr(), HMUI::ViewController::AnimationDirection::Horizontal, nullptr, true);
        }
    }

    HMUI::FlowCoordinator* ScoreSaberMenuNavigator::DeepestChildFlowCoordinator(HMUI::FlowCoordinator* root)
    {
        auto* current = root;
        while (current && current->get_childFlowCoordinator() && current->get_childFlowCoordinator().ptr() != current)
        {
            current = current->get_childFlowCoordinator().ptr();
        }
        return current;
    }
}
