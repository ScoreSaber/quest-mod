#pragma once

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Core/Presentation/RemoteImageService.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"
#include "Features/Leaderboards/UI/RemoteImageBinding.hpp"
#include "Features/Players/Domain/Player.hpp"
#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <HMUI/ModalView.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Transform.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Players::Profile, ProfileDetailView, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(HMUI::ModalView*, profileModalRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _content);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _loadingRoot);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _avatarImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _flagImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _prefixImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _nameText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statusTag);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statusText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _ppText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _followersText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _globalRankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _countryRankImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _countryRankText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _headsetImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _leftControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _rightControllerImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _scoresButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _badges);

    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard0);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard1);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard2);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard3);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard4);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard5);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard6);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::RectTransform*, _statCard7);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue0);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue1);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue2);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue3);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue4);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue5);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue6);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statValue7);

    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge0);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge1);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge2);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge3);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge4);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ImageView*, _badge5);

    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::RemoteImageService*, _remoteImageService);
    DECLARE_INSTANCE_FIELD_PRIVATE(Leaderboards::UI::LeaderboardDeviceIconService*, _deviceIcons);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);

    DECLARE_INSTANCE_METHOD(void, OpenScores);
    DECLARE_INSTANCE_METHOD(void, OpenProfile);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<const std::string&> ScoresSelected;

    static ProfileDetailView* Create(UnityEngine::Transform* parent);

    void Show();
    void Hide(bool animated = true);
    void ShowProfile(const std::string& playerId);

  private:
    void Initialize(UnityEngine::Transform* parent);
    void OnNameClicked();
    void SetLoadingState(bool loading);
    void Apply(const Data::Player& player);
    void ApplyCrown(const std::string& playerId);
    void DisposeBindings();

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _avatarBinding;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _flagBinding;
    std::unique_ptr<Leaderboards::UI::RemoteImageBinding> _countryRankBinding;
    std::array<std::unique_ptr<Leaderboards::UI::RemoteImageBinding>, 6> _badgeBindings;
    std::optional<Data::Player> _player;
    uint64_t _loadGeneration = 0;
};
