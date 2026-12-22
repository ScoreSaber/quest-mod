#pragma once

#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/Players/Domain/Player.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/CanvasGroup.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/EventSystems/IEventSystemHandler.hpp>
#include <UnityEngine/EventSystems/IPointerClickHandler.hpp>
#include <UnityEngine/EventSystems/IPointerEnterHandler.hpp>
#include <UnityEngine/EventSystems/IPointerExitHandler.hpp>
#include <UnityEngine/EventSystems/PointerEventData.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::MainMenu::MainFlow::GlobalLeaderboard,
    RankingsRowView,
    UnityEngine::MonoBehaviour,
    UnityEngine::EventSystems::IPointerClickHandler*,
    UnityEngine::EventSystems::IPointerEnterHandler*,
    UnityEngine::EventSystems::IPointerExitHandler*,
    UnityEngine::EventSystems::IEventSystemHandler*) {

    DECLARE_INSTANCE_FIELD(UnityEngine::RectTransform*, Content);
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, Background);
    DECLARE_INSTANCE_FIELD(Core::Presentation::UIAnimator*, Animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::CanvasGroup*, _canvasGroup);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _rankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _nameText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _playsText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _rankedPlaysText);

    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerClick, &UnityEngine::EventSystems::IPointerClickHandler::OnPointerClick, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerEnter, &UnityEngine::EventSystems::IPointerEnterHandler::OnPointerEnter, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPointerExit, &UnityEngine::EventSystems::IPointerExitHandler::OnPointerExit, UnityEngine::EventSystems::PointerEventData* eventData);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    static constexpr float RowHeight = 6.6f;

    static void CreateHeader(UnityEngine::RectTransform* stack);
    void Initialize(Core::Presentation::RemoteImageService* remoteImageService,
                    Core::Presentation::ScoreSaberUIMaterials* materials,
                    std::function<void(const Data::Player&)> selected,
                    Core::Presentation::UIAnimator* animator);
    void Bind(const Data::Player& player, const std::string& rankText, bool highlighted);
    void ClearRow();

  private:
    UnityEngine::Color RestingBackgroundColor() const;

    std::unique_ptr<Leaderboards::UI::StatChip> _ppChip;
    std::unique_ptr<Leaderboards::UI::StatChip> _accuracyChip;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _avatarBinding;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _flagBinding;
    std::function<void(const Data::Player&)> _selected;
    std::optional<Data::Player> _player;
    bool _highlighted = false;
};
