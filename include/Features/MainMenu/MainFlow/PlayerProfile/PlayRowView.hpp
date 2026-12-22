#pragma once

#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/Players/Domain/PlayerPlay.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerClickHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile,
    PlayRowView,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerClickHandler*,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {

    DECLARE_INSTANCE_FIELD(UnityEngine::RectTransform*, Content);
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, Background);
    DECLARE_INSTANCE_FIELD(Core::Presentation::UIAnimator*, Animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _rankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _ageText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _songText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _detailText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _headsetImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _leftControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _rightControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(Leaderboards::UI::LeaderboardDeviceIconService*, _deviceIcons);

    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerClick, &UnityEngine::EventSystems::IPointerClickHandler::OnPointerClick, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    static constexpr float RowHeight = 8.8f;

    void Initialize(Core::Presentation::RemoteImageService* remoteImageService,
                    Core::Presentation::ScoreSaberUIMaterials* materials,
                    Leaderboards::UI::LeaderboardDeviceIconService* deviceIcons,
                    std::function<void(const Data::PlayerPlay&)> selected,
                    std::function<void(const Data::PlayerPlay&)> mapSelected,
                    Core::Presentation::UIAnimator* animator);
    void Bind(const Data::PlayerPlay& play);
    void ClearRow();

  private:
    void SongClicked();
    void ShowDevices(const Data::Score& score);
    static void PlaceText(HMUI::CurvedTextMeshPro* text, float width, float y);
    static float PlaceChip(Leaderboards::UI::StatChip* chip, float right);

    std::unique_ptr<Leaderboards::UI::StatChip> _outcomeChip;
    std::unique_ptr<Leaderboards::UI::StatChip> _accuracyChip;
    std::unique_ptr<Leaderboards::UI::StatChip> _ppChip;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _coverBinding;
    std::function<void(const Data::PlayerPlay&)> _selected;
    std::function<void(const Data::PlayerPlay&)> _mapSelected;
    std::optional<Data::PlayerPlay> _play;
};
