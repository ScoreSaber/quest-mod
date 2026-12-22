#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreDetailView.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Core/Presentation/PlayerPresentation.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Core/Presentation/SegmentedTabs.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreAgeFormatter.hpp"
#include "Utils/AsyncUtils.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <HMUI/HoverHint.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/UI/LayoutRebuilder.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI::ScoreDetails, ScoreDetailView);

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    namespace
    {
        constexpr float ModalWidth = 88.0f;
        constexpr float ChromeHeight = 19.1f;
        constexpr float EmptyStatsHeight = 7.0f;
        constexpr float LoadingStatsHeight = 14.0f;
        constexpr float HandsHeight = 20.2f;
        constexpr float ChartTabsHeight = 5.0f;
        constexpr float ChartHeight = 16.4f;
        constexpr float StatsSpacing = 0.8f;
        constexpr float NameMaxWidth = 37.0f;
        constexpr float NameHeight = 5.0f;
        constexpr float ChipHeight = 4.8f;
        constexpr float ChipFontSize = 3.05f;

        void SetPreferredHeight(UnityEngine::RectTransform* target, float height)
        {
            if (!target) return;
            auto* layout = target->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (!layout) layout = target->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
            layout->set_preferredHeight(height);
        }

        std::string FormatOutcomeSubtitle(const Data::Score& score)
        {
            auto outcome = Core::Gameplay::FromString(score.playOutcome);
            if (outcome == Core::Gameplay::ScoreSaberPlayOutcome::Clear)
            {
                return {};
            }

            std::string_view verb = "Restarted";
            if (outcome == Core::Gameplay::ScoreSaberPlayOutcome::Fail)
            {
                verb = "Failed";
            }
            else if (outcome == Core::Gameplay::ScoreSaberPlayOutcome::Quit)
            {
                verb = "Quit";
            }
            return fmt::format("{} at {}  \xC2\xB7  ", verb, LeaderboardFormatting::Duration(score.playOutcomeTime.value_or(0.0)));
        }
    }

    void ScoreDetailView::ctor(
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        LeaderboardDeviceIconService* deviceIcons,
        Core::Presentation::UIAnimator* animator)
    {
        INVOKE_CTOR();
        _remoteImageService = remoteImageService;
        _materials = materials;
        _deviceIcons = deviceIcons;
        _animator = animator;
    }

    void ScoreDetailView::Attach(UnityEngine::Transform* parent)
    {
        if (!detailModalRoot && parent)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::ScoreDetailModal_bsml, parent, this);
            Parsed();
        }
    }

    void ScoreDetailView::Parsed()
    {
        _avatarBinding = std::make_unique<RemoteImageBinding>(_avatarImage, _remoteImageService, nullptr, true);
        _flagBinding = std::make_unique<RemoteImageBinding>(_flagImage, _remoteImageService);

        _accuracyChip = std::make_unique<StatChip>(_chipRow, "Accuracy", ChipHeight, ChipFontSize);
        _ppChip = std::make_unique<StatChip>(_chipRow, "PP", ChipHeight, ChipFontSize);
        _comboChip = std::make_unique<StatChip>(_chipRow, "Combo", ChipHeight, ChipFontSize);
        _scoreChip = std::make_unique<StatChip>(_chipRow, "Score", ChipHeight, ChipFontSize);
        _maxComboChip = std::make_unique<StatChip>(_chipRow, "MaxCombo", ChipHeight, ChipFontSize);
        _modifiersChip = std::make_unique<StatChip>(_chipRow, "Modifiers", ChipHeight, ChipFontSize);

        auto* ring = Core::Presentation::ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.icons.ring.png");
        _statsView = std::make_unique<ScoreStatsView>(_hands, _statChips, ring, _materials, _animator);
        _chartView = std::make_unique<ScoreChartView>(_chart, _animator);
        Core::Presentation::SegmentedTabs::Configure(_chartTabs, {"Accuracy", "Per hand"}, 2.85f, 36.0f, 4.8f);
        ApplyChartTab();
    }

    void ScoreDetailView::Show()
    {
        UIElements::ShowModal(detailModalRoot);
    }

    void ScoreDetailView::Hide(bool animated)
    {
        ++_statsGeneration;
        if (!detailModalRoot)
        {
            return;
        }
        if (animated)
        {
            detailModalRoot->Hide(true, nullptr);
        }
        else
        {
            UIElements::HideModalImmediate(detailModalRoot);
        }
    }

    void ScoreDetailView::SetScoreInfo(const Data::Score& score, bool ranked, double accuracy, std::function<void()> watchReplay, bool replayDownloading, StatsLoader statsLoader)
    {
        _score = score;
        _watchReplay = std::move(watchReplay);
        _replayDownloading = replayDownloading;
        bool legacy = score.maxCombo == 0 && score.missedNotes == 0 && score.badCuts == 0;
        auto outcome = Core::Gameplay::FromString(score.playOutcome);

        if (_avatarBinding) _avatarBinding->Load(score.leaderboardPlayerInfo.profilePicture);
        if (_flagBinding) _flagBinding->Load(Core::Api::ScoreSaberUrls::Flag(score.leaderboardPlayerInfo.country.value_or("")));
        ApplyCrown(score.leaderboardPlayerInfo.id.value_or(""));

        if (_nameText)
        {
            std::string nameUtf8 = Paper::StringConvert::from_utf16(score.leaderboardPlayerInfo.name.value_or(u""));
            StringW nameStr(nameUtf8);
            _nameText->set_text(nameStr);
            _nameText->ForceMeshUpdate(true, true);
            float preferred = _nameText->GetPreferredValues(nameStr).x;
            UIElements::FixTextSize(_nameText, preferred > 0.0f ? std::min(preferred + 0.6f, NameMaxWidth) : NameMaxWidth, NameHeight);
            auto color = LeaderboardStyle::PlayerNameFromPermissions(score.leaderboardPlayerInfo.permissions.value_or(0));
            _nameText->set_defaultColor(color);
            _nameText->set_color(color);
        }

        if (_subtitleText)
        {
            std::string rankLabel = score.rank > 0 ? fmt::format("#{}  \xC2\xB7  ", LeaderboardFormatting::Number(score.rank)) : "";
            std::string outcomeLabel = FormatOutcomeSubtitle(score);
            _subtitleText->set_text(StringW(rankLabel + outcomeLabel + ScoreAgeFormatter::FormatAgo(score.timeSet)));
        }

        if (_deviceIcons)
        {
            _deviceIcons->ShowDevices(_headsetImage, _leftControllerImage, _rightControllerImage, score);
        }

        _accuracyChip->Set(LeaderboardFormatting::Percent(accuracy), LeaderboardStyle::Accuracy);

        bool hasPP = ranked && score.pp > 0.0;
        _ppChip->SetActive(hasPP);
        if (hasPP)
        {
            _ppChip->Set(LeaderboardFormatting::PP(score.pp), LeaderboardStyle::PP);
        }

        _comboChip->SetActive(!legacy);
        if (!legacy)
        {
            int mistakes = score.missedNotes + score.badCuts;
            bool showFc = score.fullCombo && outcome == Core::Gameplay::ScoreSaberPlayOutcome::Clear;
            std::string label = showFc
                ? "Full combo"
                : (mistakes == 0 ? "No misses" : fmt::format("{} {}", LeaderboardFormatting::Number(mistakes), mistakes == 1 ? "miss" : "misses"));
            _comboChip->Set(label, (showFc || mistakes == 0) ? LeaderboardStyle::PositiveText : LeaderboardStyle::Negative);
        }

        _scoreChip->SetLabelled("Score", LeaderboardFormatting::Number(score.modifiedScore), LeaderboardStyle::Border);

        _maxComboChip->SetActive(!legacy);
        if (!legacy)
        {
            _maxComboChip->SetLabelled("Max combo", LeaderboardFormatting::Number(score.maxCombo), LeaderboardStyle::Border);
        }

        bool hasMods = !score.modifiers.empty();
        _modifiersChip->SetActive(hasMods);
        if (hasMods)
        {
            _modifiersChip->SetLabelled("Mods", score.modifiers, LeaderboardStyle::Primary);
        }

        if (_chipRow)
        {
            UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(_chipRow);
        }
        UpdateReplayButton();
        LoadStats(score, std::move(statsLoader));
    }

    void ScoreDetailView::AllowReplayWatching(bool value)
    {
        _allowReplayWatching = value;
        UpdateReplayButton();
    }

    void ScoreDetailView::SetReplayDownloading(bool downloading)
    {
        _replayDownloading = downloading;
        UpdateReplayButton();
    }

    void ScoreDetailView::ApplyCrown(const std::string& playerId)
    {
        if (!_prefixImage) return;
        auto [crownImage, hint] = Core::Presentation::PlayerPresentation::GetCrownDetails(playerId);
        bool hasCrown = !crownImage.empty();
        _prefixImage->get_gameObject()->SetActive(hasCrown);
        if (auto* hoverHint = _prefixImage->GetComponent<HMUI::HoverHint*>())
        {
            hoverHint->set_text(StringW(hint));
        }
        if (hasCrown)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_prefixImage, crownImage);
        }
        else
        {
            _prefixImage->set_sprite(nullptr);
        }
    }

    void ScoreDetailView::UpdateReplayButton()
    {
        if (!_replayButton) return;
        bool enabled = CanWatchReplay();
        auto content = enabled ? LeaderboardStyle::Foreground : LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.45f);
        if (_replayButton->Background)
        {
            _replayButton->Background->set_raycastTarget(enabled);
            _replayButton->Background->set_defaultColor(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, enabled ? 0.55f : 0.2f));
        }
        if (_replayButton->Icon) _replayButton->Icon->set_color(content);
        if (_replayButton->Label)
        {
            _replayButton->Label->set_color(content);
            _replayButton->Label->set_text(_replayDownloading ? "Loading" : "Replay");
        }
    }

    bool ScoreDetailView::CanWatchReplay() const
    {
        return _score.has_value() && static_cast<bool>(_watchReplay) && _allowReplayWatching && !_replayDownloading;
    }

    void ScoreDetailView::LoadStats(const Data::Score& score, StatsLoader statsLoader)
    {
        uint64_t gen = ++_statsGeneration;
        if (!statsLoader && (!score.hasReplay || score.id <= 0))
        {
            ShowStatsMessage("This score has no replay, so there are no detailed stats");
            return;
        }

        ShowStatsPane(StatsPane::Loading);
        ApplyStatsHeight(LoadingStatsHeight);

        int scoreId = score.id;
        bool fullCombo = score.fullCombo && Core::Gameplay::FromString(score.playOutcome) == Core::Gameplay::ScoreSaberPlayOutcome::Clear;
        SafePtr<ScoreDetailView> self(this);
        Utils::Async::Run([self, gen, scoreId, fullCombo, statsLoader = std::move(statsLoader)]() {
            std::optional<Core::Api::Generated::ScoreStatsResponse> stats;
            bool failed = false;
            try
            {
                if (statsLoader)
                {
                    stats = statsLoader();
                }
                else if (self)
                {
                    stats = self->_apiClient.GetScoreStats(scoreId);
                }
            }
            catch (const std::exception& ex)
            {
                failed = true;
                WARN("Failed to load score stats for {}: {}", scoreId, ex.what());
            }

            Utils::Async::Main([self, gen, fullCombo, stats, failed]() {
                if (!self || self->_statsGeneration != gen)
                {
                    return;
                }
                if (!stats.has_value())
                {
                    self->ShowStatsMessage(failed
                        ? "Couldn't load the detailed stats"
                        : "This score has no replay, so there are no detailed stats");
                    return;
                }

                self->ShowStatsPane(StatsPane::Content);
                float chipsHeight = self->_statsView ? self->_statsView->Set(*stats, fullCombo) : 0.0f;
                bool hasChips = chipsHeight > 0.0f;
                if (self->_statChips)
                {
                    self->_statChips->get_gameObject()->SetActive(hasChips);
                    if (hasChips) SetPreferredHeight(self->_statChips, chipsHeight);
                }
                float contentHeight = HandsHeight + ChartTabsHeight + ChartHeight + (hasChips ? chipsHeight + StatsSpacing * 3.0f : StatsSpacing * 2.0f);
                self->ApplyStatsHeight(contentHeight);
                if (self->_chartView) self->_chartView->Set(*stats);
                if (self->_animator && self->_statsContent) self->_animator->Settle(self->_statsContent);
            });
        });
    }

    void ScoreDetailView::ShowStatsMessage(std::string_view message)
    {
        ShowStatsPane(StatsPane::Message);
        if (_statsMessageText) _statsMessageText->set_text(StringW(message));
        ApplyStatsHeight(EmptyStatsHeight);
        if (_animator && _statsMessage) _animator->Settle(_statsMessage);
    }

    void ScoreDetailView::ShowStatsPane(StatsPane pane)
    {
        if (_statsLoading) _statsLoading->get_gameObject()->SetActive(pane == StatsPane::Loading);
        if (_statsContent) _statsContent->get_gameObject()->SetActive(pane == StatsPane::Content);
        if (_statsMessage) _statsMessage->get_gameObject()->SetActive(pane == StatsPane::Message);
    }

    void ScoreDetailView::ApplyStatsHeight(float statsHeight)
    {
        SetPreferredHeight(_statsStack, statsHeight);
        SetPreferredHeight(_statsContent, statsHeight);
        SetPreferredHeight(_statsLoading, statsHeight);
        SetPreferredHeight(_statsMessage, statsHeight);

        float modalHeight = ChromeHeight + statsHeight;
        SetPreferredHeight(_modalBody, modalHeight);

        if (detailModalRoot)
        {
            if (auto* modalRect = detailModalRoot->GetComponent<UnityEngine::RectTransform*>())
            {
                modalRect->set_sizeDelta({ModalWidth, modalHeight});
                UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(modalRect);
            }
        }
    }

    void ScoreDetailView::ShowProfileClicked()
    {
        if (_score.has_value() && _score->leaderboardPlayerInfo.id.has_value() && !_score->leaderboardPlayerInfo.id->empty())
        {
            ShowProfile.Invoke(*_score->leaderboardPlayerInfo.id);
        }
    }

    void ScoreDetailView::ReplayClicked()
    {
        if (!CanWatchReplay())
        {
            return;
        }
        _replayDownloading = true;
        UpdateReplayButton();
        _watchReplay();
    }

    void ScoreDetailView::ChartTabSelected(HMUI::SegmentedControl*, int index)
    {
        if (index == 1)
        {
            HandsTabClicked();
        }
        else
        {
            AccuracyTabClicked();
        }
    }

    void ScoreDetailView::AccuracyTabClicked()
    {
        if (_chartView) _chartView->ShowHands(false);
        ApplyChartTab();
    }

    void ScoreDetailView::HandsTabClicked()
    {
        if (_chartView) _chartView->ShowHands(true);
        ApplyChartTab();
    }

    void ScoreDetailView::ApplyChartTab()
    {
        if (!_chartTabs) return;
        if (_chartTabs->_cells && _chartTabs->_cells->get_Count() >= 2)
        {
            _chartTabs->SelectCellWithNumber((_chartView && _chartView->ShowingHands()) ? 1 : 0);
        }
    }

    void ScoreDetailView::Dispose()
    {
        ++_statsGeneration;
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_flagBinding) _flagBinding->Dispose();
    }
}
