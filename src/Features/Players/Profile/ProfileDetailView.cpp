#include "Utils/SafePtr.hpp"
#include "Features/Players/Profile/ProfileDetailView.hpp"

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Presentation/PlayerPresentation.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/AsyncUtils.hpp"
#include "assets.hpp"
#include "logging.hpp"

#include <HMUI/HoverHint.hpp>
#include <TMPro/FontStyles.hpp>
#include <UnityEngine/Application.hpp>
#include <UnityEngine/GameObject.hpp>
#include <bsml/shared/BSML.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

DEFINE_TYPE(ScoreSaber::Features::Players::Profile, ProfileDetailView);

namespace ScoreSaber::Features::Players::Profile
{
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr float NameMaxWidth = 18.0f;
        constexpr float NameHeight = 5.6f;

        std::string FormatJoinedMonthYear(std::string_view isoCreatedAt)
        {
            static constexpr std::array<std::string_view, 12> Months = {
                "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
            };
            if (isoCreatedAt.size() < 7) return "Unknown";
            int year = 0, month = 0;
            if (std::sscanf(std::string(isoCreatedAt.substr(0, 7)).c_str(), "%d-%d", &year, &month) != 2 || year < 2018 || month < 1 || month > 12)
            {
                return "Unknown";
            }
            return fmt::format("{} {}", Months[month - 1], year);
        }
    }

    void ProfileDetailView::ctor()
    {
        INVOKE_CTOR();
    }

    ProfileDetailView* ProfileDetailView::Create(UnityEngine::Transform* parent)
    {
        if (!parent) return nullptr;
        auto* go = UnityEngine::GameObject::New_ctor("ScoreSaberProfileDetailView");
        go->set_layer(5);
        go->get_transform()->SetParent(parent, false);
        auto* view = go->AddComponent<ProfileDetailView*>();
        view->Initialize(parent);
        return view;
    }

    void ProfileDetailView::Initialize(UnityEngine::Transform* parent)
    {
        if (auto* container = BSML::Helpers::GetDiContainer())
        {
            _materials = container->TryResolve<Core::Presentation::ScoreSaberUIMaterials*>();
            _remoteImageService = container->TryResolve<Core::Presentation::RemoteImageService*>();
            _deviceIcons = container->TryResolve<LeaderboardDeviceIconService*>();
            _animator = container->TryResolve<Core::Presentation::UIAnimator*>();
        }

        _parser = BSML::parse_and_construct(IncludedAssets::ProfileDetailModal_bsml, parent, this);

        if (_nameText)
        {
            const auto boldItalic = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic));
            const auto boldItalicUnderline = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic) | static_cast<int>(TMPro::FontStyles::Underline));
            auto* nameTarget = _nameText->get_gameObject()->GetComponent<PointerTarget*>();
            if (!nameTarget) nameTarget = _nameText->get_gameObject()->AddComponent<PointerTarget*>();
            SafePtrUnity<ProfileDetailView> self(this);
            nameTarget->Clicked = [self]() {
                if (self) self->OnNameClicked();
            };
            nameTarget->Hovered = [self, boldItalic, boldItalicUnderline](bool hovered) {
                if (self && self->_nameText)
                {
                    self->_nameText->set_fontStyle((hovered && self->_player.has_value()) ? boldItalicUnderline : boldItalic);
                }
            };
        }
        if (_statusTag) UIElements::Skew(_statusTag->GetComponent<HMUI::ImageView*>());
        for (auto* card : {_statCard0, _statCard1, _statCard2, _statCard3, _statCard4, _statCard5, _statCard6, _statCard7})
        {
            if (card) UIElements::Skew(card->GetComponent<HMUI::ImageView*>());
        }

        if (_avatarImage && _remoteImageService)
        {
            auto* blank = _materials ? _materials->BlankSprite() : nullptr;
            _avatarBinding = std::make_unique<RemoteImageBinding>(_avatarImage, _remoteImageService, blank, true);
        }
        if (_flagImage && _remoteImageService)
        {
            _flagBinding = std::make_unique<RemoteImageBinding>(_flagImage, _remoteImageService);
        }
        if (_countryRankImage && _remoteImageService)
        {
            _countryRankBinding = std::make_unique<RemoteImageBinding>(_countryRankImage, _remoteImageService);
        }
        std::array<HMUI::ImageView*, 6> badgeImages = {_badge0, _badge1, _badge2, _badge3, _badge4, _badge5};
        for (size_t i = 0; i < badgeImages.size(); ++i)
        {
            if (badgeImages[i] && _remoteImageService)
            {
                _badgeBindings[i] = std::make_unique<RemoteImageBinding>(badgeImages[i], _remoteImageService, nullptr, false, true);
            }
        }
    }

    void ProfileDetailView::Show()
    {
        UIElements::ShowModal(profileModalRoot);
    }

    void ProfileDetailView::Hide(bool animated)
    {
        ++_loadGeneration;
        if (_nameText)
        {
            _nameText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
        }
        if (profileModalRoot)
        {
            if (animated)
            {
                profileModalRoot->Hide(true, nullptr);
            }
            else
            {
                UIElements::HideModalImmediate(profileModalRoot);
            }
        }
    }

    void ProfileDetailView::ShowProfile(const std::string& playerId)
    {
        if (playerId.empty()) return;
        uint64_t gen = ++_loadGeneration;
        SetLoadingState(true);

        SafePtrUnity<ProfileDetailView> self(this);
        Utils::Async::RunThenMain(
            [playerId]() -> std::optional<Data::Player> {
                try
                {
                    Core::Api::ScoreSaberApiClient apiClient;
                    return apiClient.GetPlayerProfile(playerId, true);
                }
                catch (const std::exception& ex)
                {
                    ERROR("Failed to load ScoreSaber player profile {}: {:s}", playerId, ex.what());
                    return std::nullopt;
                }
            },
            [self, gen](std::optional<Data::Player> result) {
                if (!self || self->_loadGeneration != gen) return;
                if (!result.has_value())
                {
                    self->SetLoadingState(false);
                    if (self->profileModalRoot) self->profileModalRoot->Hide(true, nullptr);
                    return;
                }
                self->Apply(*result);
                self->SetLoadingState(false);
                if (self->_animator)
                {
                    if (self->_content) self->_animator->Settle(self->_content);
                    std::vector<UnityEngine::Component*> cards;
                    for (auto* card : {self->_statCard0, self->_statCard1, self->_statCard2, self->_statCard3,
                                       self->_statCard4, self->_statCard5, self->_statCard6, self->_statCard7})
                    {
                        if (card) cards.push_back(card);
                    }
                    self->_animator->SettleAll(cards, 0.08f);
                }
            });
    }

    void ProfileDetailView::SetLoadingState(bool loading)
    {
        if (_content) _content->get_gameObject()->SetActive(!loading);
        if (_loadingRoot) _loadingRoot->get_gameObject()->SetActive(loading);
    }

    void ProfileDetailView::Apply(const Data::Player& player)
    {
        _player = player;

        if (_avatarBinding) _avatarBinding->Load(player.profilePicture);
        std::string flagUrl = Core::Api::ScoreSaberUrls::Flag(player.country);
        if (_flagBinding) _flagBinding->Load(flagUrl);
        if (_countryRankBinding) _countryRankBinding->Load(flagUrl);
        ApplyCrown(player.id);

        if (_nameText)
        {
            _nameText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            _nameText->set_raycastTarget(true);
            std::string nameUtf8 = !player.plainName.empty() ? player.plainName : Paper::StringConvert::from_utf16(player.name);
            StringW nameStr(nameUtf8);
            _nameText->set_text(nameStr);
            float preferred = _nameText->GetPreferredValues(nameStr).x;
            UIElements::FixTextSize(_nameText, preferred > 0.0f ? std::min(preferred + 0.4f, NameMaxWidth) : NameMaxWidth, NameHeight);
            _nameText->set_color(LeaderboardStyle::PlayerName(player));
        }

        if (_statusTag && _statusText)
        {
            std::string_view status = player.banned ? "BANNED" : player.inactive ? "INACTIVE" : "";
            _statusTag->get_gameObject()->SetActive(!status.empty());
            _statusText->set_text(StringW(status));
            _statusText->set_color(player.banned ? LeaderboardStyle::Negative : LeaderboardStyle::Muted);
        }

        if (_ppText) _ppText->set_text(StringW(LeaderboardFormatting::PPPill(player.pp)));
        if (_followersText)
        {
            std::string_view label = player.followers == 1 ? "follower" : "followers";
            _followersText->set_text(StringW(fmt::format("{} {}  \xC2\xB7  {} following",
                LeaderboardFormatting::Number(player.followers), label, LeaderboardFormatting::Number(player.following))));
        }

        if (_globalRankText) _globalRankText->set_text(StringW("#" + LeaderboardFormatting::Number(player.rank)));
        if (_countryRankText) _countryRankText->set_text(StringW("#" + LeaderboardFormatting::Number(player.countryRank)));

        Data::ScoreStats stats = player.scoreStats.value_or(Data::ScoreStats{});
        if (_deviceIcons)
        {
            std::optional<std::string> hmd = stats.deviceHmd.empty() ? std::nullopt : std::make_optional(stats.deviceHmd);
            std::optional<std::string> left = stats.deviceControllerLeft.empty() ? std::nullopt : std::make_optional(stats.deviceControllerLeft);
            std::optional<std::string> right = stats.deviceControllerRight.empty() ? std::nullopt : std::make_optional(stats.deviceControllerRight);
            _deviceIcons->ShowHeadset(_headsetImage, hmd);
            _deviceIcons->ShowController(_leftControllerImage, left, hmd, true);
            _deviceIcons->ShowController(_rightControllerImage, right, hmd, false);
        }

        auto setCard = [](HMUI::CurvedTextMeshPro* text, const std::string& value, UnityEngine::Color color) {
            if (!text) return;
            text->set_text(StringW(value));
            text->set_color(color);
        };
        setCard(_statValue0, LeaderboardFormatting::Number(stats.rankedPlayCount), LeaderboardStyle::Foreground);
        setCard(_statValue1, LeaderboardFormatting::Compact(stats.totalRankedScore), LeaderboardStyle::Foreground);
        setCard(_statValue2, LeaderboardFormatting::Percent(stats.averageRankedAccuracy), LeaderboardStyle::Accuracy);
        setCard(_statValue3, LeaderboardFormatting::Percent(stats.weightedAverageAccuracy), LeaderboardStyle::Foreground);
        setCard(_statValue4, LeaderboardFormatting::Number(stats.totalPlayedLeaderboards > 0 ? stats.totalPlayedLeaderboards : stats.totalPlayCount), LeaderboardStyle::Foreground);
        setCard(_statValue5, LeaderboardFormatting::Compact(stats.totalScore), LeaderboardStyle::Foreground);
        setCard(_statValue6, FormatJoinedMonthYear(player.createdAt), LeaderboardStyle::Foreground);
        setCard(_statValue7, LeaderboardFormatting::Number(stats.replaysWatched), LeaderboardStyle::Foreground);

        if (_badges) _badges->get_gameObject()->SetActive(!player.badges.empty());
        std::array<HMUI::ImageView*, 6> badgeImages = {_badge0, _badge1, _badge2, _badge3, _badge4, _badge5};
        for (size_t i = 0; i < badgeImages.size(); ++i)
        {
            bool hasBadge = i < player.badges.size();
            if (badgeImages[i])
            {
                badgeImages[i]->get_gameObject()->SetActive(hasBadge);
                if (auto* hint = badgeImages[i]->GetComponent<HMUI::HoverHint*>())
                {
                    hint->set_text(StringW(hasBadge ? player.badges[i].description : ""));
                }
            }
            if (_badgeBindings[i])
            {
                _badgeBindings[i]->Load(hasBadge ? player.badges[i].image : "");
            }
        }
    }

    void ProfileDetailView::ApplyCrown(const std::string& playerId)
    {
        if (!_prefixImage) return;
        auto crown = Core::Presentation::PlayerPresentation::GetCrownDetails(playerId);
        bool hasCrown = !crown.image.empty();
        _prefixImage->get_gameObject()->SetActive(hasCrown);
        if (auto* hint = _prefixImage->GetComponent<HMUI::HoverHint*>())
        {
            hint->set_text(StringW(crown.description));
        }
        if (hasCrown)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_prefixImage, crown.image);
        }
        else
        {
            _prefixImage->set_sprite(nullptr);
        }
    }

    void ProfileDetailView::OnNameClicked()
    {
        if (!_player.has_value()) return;
        UIElements::PlayClickSound();
        OpenScores();
    }

    void ProfileDetailView::OpenScores()
    {
        if (!_player.has_value()) return;
        std::string playerId = _player->id;
        Hide(false);
        ScoresSelected.Invoke(playerId);
    }

    void ProfileDetailView::OpenProfile()
    {
        if (_player.has_value() && !_player->id.empty())
        {
            UnityEngine::Application::OpenURL(StringW(Core::Api::ScoreSaberUrls::Player(_player->id)));
        }
    }

    void ProfileDetailView::DisposeBindings()
    {
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_flagBinding) _flagBinding->Dispose();
        if (_countryRankBinding) _countryRankBinding->Dispose();
        for (auto& binding : _badgeBindings)
        {
            if (binding) binding->Dispose();
        }
    }

    void ProfileDetailView::OnDestroy()
    {
        ++_loadGeneration;
        DisposeBindings();
    }
}
