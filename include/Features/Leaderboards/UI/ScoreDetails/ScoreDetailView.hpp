#pragma once
#include <System/Object.hpp>

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/Domain/Score.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreChartView.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreStatsView.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ModalView.hpp>
#include <HMUI/SegmentedControl.hpp>
#include <HMUI/TextSegmentedControl.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Transform.hpp>
#include <bsml/shared/BSML/Components/ClickableText.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI::ScoreDetails, ScoreDetailView, System::Object) {
    DECLARE_INSTANCE_FIELD(HMUI::ModalView*, detailModalRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _modalBody);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _avatarImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _flagImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _prefixImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableText*, _nameText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _subtitleText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _headsetImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _leftControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _rightControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _replayButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _chipRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statsStack);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statsContent);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statsLoading);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statsMessage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statsMessageText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _hands);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statChips);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _chart);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::TextSegmentedControl*, _chartTabs);

    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardDeviceIconService*, _deviceIcons);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);

    DECLARE_INSTANCE_METHOD(void, ShowProfileClicked);
    DECLARE_INSTANCE_METHOD(void, ReplayClicked);
    DECLARE_INSTANCE_METHOD(void, ChartTabSelected, HMUI::SegmentedControl* control, int index);
    DECLARE_CTOR(ctor,
                 Core::Presentation::RemoteImageService* remoteImageService,
                 Core::Presentation::ScoreSaberUIMaterials* materials,
                 LeaderboardDeviceIconService* deviceIcons,
                 Core::Presentation::UIAnimator* animator);

  public:
    using StatsLoader = std::function<std::optional<Core::Api::Generated::ScoreStatsResponse>()>;

    Utils::Event<const std::string&> ShowProfile;

    void Attach(UnityEngine::Transform* parent);
    void Show();
    void Hide(bool animated = true);
    void SetScoreInfo(const Data::Score& score, bool ranked, double accuracy, std::function<void()> watchReplay, bool replayDownloading, StatsLoader statsLoader = nullptr);
    void AllowReplayWatching(bool value);
    void SetReplayDownloading(bool downloading);
    void Dispose();

  private:
    enum class StatsPane { Loading, Content, Message };

    void Parsed();
    void ApplyCrown(const std::string& playerId);
    void UpdateReplayButton();
    bool CanWatchReplay() const;
    void LoadStats(const Data::Score& score, StatsLoader statsLoader);
    void ShowStatsMessage(std::string_view message);
    void ShowStatsPane(StatsPane pane);
    void ApplyStatsHeight(float statsHeight);
    void AccuracyTabClicked();
    void HandsTabClicked();
    void ApplyChartTab();

    std::shared_ptr<BSML::BSMLParser> _parser;
    Core::Api::ScoreSaberApiClient _apiClient;
    std::unique_ptr<RemoteImageBinding> _avatarBinding;
    std::unique_ptr<RemoteImageBinding> _flagBinding;
    std::unique_ptr<StatChip> _accuracyChip;
    std::unique_ptr<StatChip> _ppChip;
    std::unique_ptr<StatChip> _comboChip;
    std::unique_ptr<StatChip> _scoreChip;
    std::unique_ptr<StatChip> _maxComboChip;
    std::unique_ptr<StatChip> _modifiersChip;
    std::unique_ptr<ScoreStatsView> _statsView;
    std::unique_ptr<ScoreChartView> _chartView;
    std::optional<Data::Score> _score;
    std::function<void()> _watchReplay;
    uint64_t _statsGeneration = 0;
    bool _replayDownloading = false;
    bool _allowReplayWatching = true;
};
