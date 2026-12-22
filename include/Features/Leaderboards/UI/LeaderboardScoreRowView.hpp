#pragma once

#include "Core/Configuration/SettingsService.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/Domain/ScoreMap.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerClickHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Leaderboards::UI,
    LeaderboardScoreRowView,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerClickHandler*,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {

    DECLARE_INSTANCE_FIELD(UnityEngine::RectTransform*, Content);
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, Background);
    DECLARE_INSTANCE_FIELD(Core::Presentation::UIAnimator*, Animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Configuration::SettingsService*, _settings);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _separator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _rankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _flagImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _avatarImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _nameText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _headsetImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _leftControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _rightControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(LeaderboardDeviceIconService*, _deviceIcons);

    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerClick, &UnityEngine::EventSystems::IPointerClickHandler::OnPointerClick, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    void Initialize(Core::Configuration::SettingsService* settings,
                    Core::Presentation::RemoteImageService* remoteImageService,
                    Core::Presentation::ScoreSaberUIMaterials* materials,
                    LeaderboardDeviceIconService* deviceIcons,
                    std::function<void(const Data::ScoreMap&)> selected,
                    std::function<void(const std::string&)> playerSelected,
                    Core::Presentation::UIAnimator* animator,
                    UnityEngine::UI::Image* separatorTemplate = nullptr);
    void Bind(const Data::ScoreMap& score, bool ranked, bool highlighted, bool showSeparator = true, std::optional<int> rankOverride = std::nullopt, bool showBackground = false);
    void ClearRow();

  private:
    void LayOut(bool showFlag, bool showAvatar, bool showDevices, bool hasModifiers, bool hasAge, bool hasScore, bool hasAccuracy, bool hasPP, bool hasCombo);
    void NameClicked();

    std::unique_ptr<StatChip> _modifiersChip;
    std::unique_ptr<StatChip> _ageChip;
    std::unique_ptr<StatChip> _scoreChip;
    std::unique_ptr<StatChip> _accuracyChip;
    std::unique_ptr<StatChip> _ppChip;
    std::unique_ptr<StatChip> _comboChip;
    std::unique_ptr<RemoteImageBinding> _avatarBinding;
    std::unique_ptr<RemoteImageBinding> _flagBinding;
    std::function<void(const Data::ScoreMap&)> _selected;
    std::function<void(const std::string&)> _playerSelected;
    std::optional<Data::ScoreMap> _score;
    bool _highlighted = false;
    UnityEngine::Color _restingBackgroundColor = UnityEngine::Color::get_clear();
};
