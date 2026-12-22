#include "Features/MainMenu/MainFlow/GlobalLeaderboard/RankingsRowView.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/GameObject.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::GlobalLeaderboard, RankingsRowView);

namespace ScoreSaber::Features::MainMenu::MainFlow::GlobalLeaderboard
{
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr float ChipHeight = 4.8f;
        constexpr float ChipFontSize = 3.3f;

        constexpr float RankRight = -48.0f;
        constexpr float AvatarX = -44.0f;
        constexpr float FlagX = -38.4f;
        constexpr float NameLeft = -35.4f;
        constexpr float NameRight = 2.0f;
        constexpr float PPX = 11.5f;
        constexpr float PlaysX = 25.5f;
        constexpr float RankedPlaysX = 36.5f;
        constexpr float AccuracyX = 51.6f;
    }

    void RankingsRowView::ctor()
    {
        INVOKE_CTOR();
    }

    UnityEngine::Color RankingsRowView::RestingBackgroundColor() const
    {
        return _highlighted
            ? LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.1f)
            : LeaderboardStyle::WithAlpha(LeaderboardStyle::Panel, 0.4f);
    }

    void RankingsRowView::CreateHeader(UnityEngine::RectTransform* stack)
    {
        if (!stack) return;
        auto* header = UIElements::CreateFreeRect(stack, "ColumnHeader");
        auto label = [&](const char* text, float x, float width, TMPro::TextAlignmentOptions alignment) {
            auto* textView = UIElements::CreateText(header, text, {x, 0.0f}, {width, 3.8f}, 2.8f, alignment);
            textView->set_text(StringW(text));
            textView->set_color(LeaderboardStyle::Muted);
        };

        label("Rank", RankRight - 6.0f, 12.0f, TMPro::TextAlignmentOptions::Right);
        label("Player", AvatarX + 10.0f, 25.0f, TMPro::TextAlignmentOptions::Left);
        label("PP", PPX, 16.0f, TMPro::TextAlignmentOptions::Center);
        label("Plays", PlaysX, 11.0f, TMPro::TextAlignmentOptions::Center);
        label("Ranked", RankedPlaysX, 11.0f, TMPro::TextAlignmentOptions::Center);
        label("Ranked acc", AccuracyX, 14.0f, TMPro::TextAlignmentOptions::Center);
    }

    void RankingsRowView::Initialize(
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        std::function<void(const Data::Player&)> selected,
        Core::Presentation::UIAnimator* animator)
    {
        _selected = std::move(selected);
        Animator = animator;
        _canvasGroup = get_gameObject()->AddComponent<UnityEngine::CanvasGroup*>();

        auto* root = RecycledRowChrome::InitializeContent(get_gameObject());
        Content = root;
        Background = RecycledRowChrome::InitializeHoverBackground(Content, materials);

        _rankText = UIElements::CreateNumber(root, "Rank", {RankRight - 6.0f, 0.0f}, {12.0f, 5.8f}, 3.7f, TMPro::TextAlignmentOptions::Right);
        _rankText->set_fontSizeMin(2.4f);
        _rankText->set_fontSizeMax(3.7f);
        _rankText->set_enableAutoSizing(true);
        _rankText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));

        auto* avatar = UIElements::CreateAvatar(root, {AvatarX, 0.0f}, 4.8f);
        _avatarBinding = std::make_unique<RemoteImageBinding>(avatar, remoteImageService, nullptr, true);

        auto* flag = UIElements::CreateImage(root, "Flag", {FlagX, 0.0f}, {3.4f, 3.4f});
        flag->set_preserveAspect(true);
        UIElements::Skew(flag);
        _flagBinding = std::make_unique<RemoteImageBinding>(flag, remoteImageService);

        float nameWidth = NameRight - NameLeft;
        _nameText = UIElements::CreateText(root, "PlayerName", {NameLeft + nameWidth * 0.5f, 0.0f}, {nameWidth, 5.8f}, 3.6f, TMPro::TextAlignmentOptions::Left);
        _nameText->set_fontStyle(TMPro::FontStyles::Italic);
        _nameText->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);

        _ppChip = std::make_unique<StatChip>(root, "PP", ChipHeight, ChipFontSize, 16.0f);
        _ppChip->SetX(PPX);
        _playsText = UIElements::CreateNumber(root, "Plays", {PlaysX, 0.0f}, {11.0f, 5.0f}, 3.4f, TMPro::TextAlignmentOptions::Center);
        _playsText->set_fontStyle(TMPro::FontStyles::Italic);
        _playsText->set_color(LeaderboardStyle::Muted);
        _rankedPlaysText = UIElements::CreateNumber(root, "RankedPlays", {RankedPlaysX, 0.0f}, {11.0f, 5.0f}, 3.4f, TMPro::TextAlignmentOptions::Center);
        _rankedPlaysText->set_fontStyle(TMPro::FontStyles::Italic);
        _accuracyChip = std::make_unique<StatChip>(root, "Accuracy", ChipHeight, ChipFontSize, 12.6f);
        _accuracyChip->SetX(AccuracyX);
    }

    void RankingsRowView::Bind(const Data::Player& player, const std::string& rankText, bool highlighted)
    {
        _player = player;
        _highlighted = highlighted;
        RecycledRowChrome::ResetBackground(Background, Animator, RestingBackgroundColor());
        if (_canvasGroup) _canvasGroup->set_alpha(player.inactive ? 0.6f : 1.0f);

        if (_rankText) _rankText->set_text(StringW(rankText));
        if (_nameText)
        {
            std::string nameUtf8 = !player.plainName.empty() ? player.plainName : Paper::StringConvert::from_utf16(player.name);
            _nameText->set_text(StringW(nameUtf8));
            _nameText->set_color(highlighted ? LeaderboardStyle::Primary : LeaderboardStyle::PlayerName(player));
        }

        if (_avatarBinding) _avatarBinding->Load(player.profilePicture);
        if (_flagBinding) _flagBinding->Load(Core::Api::ScoreSaberUrls::Flag(player.country));

        Data::ScoreStats stats = player.scoreStats.value_or(Data::ScoreStats{});
        if (_ppChip) _ppChip->Set(LeaderboardFormatting::PP(player.pp), LeaderboardStyle::PP);
        if (_playsText) _playsText->set_text(StringW(LeaderboardFormatting::Number(stats.totalPlayedLeaderboards > 0 ? stats.totalPlayedLeaderboards : stats.totalPlayCount)));
        if (_rankedPlaysText) _rankedPlaysText->set_text(StringW(LeaderboardFormatting::Number(stats.rankedPlayCount)));
        if (_accuracyChip) _accuracyChip->Set(LeaderboardFormatting::Percent(stats.averageRankedAccuracy), LeaderboardStyle::Accuracy);
    }

    void RankingsRowView::ClearRow()
    {
        _player.reset();
        _highlighted = false;
        if (_avatarBinding) _avatarBinding->Clear();
        if (_flagBinding) _flagBinding->Clear();
        RecycledRowChrome::ClearChrome(Content, Background, Animator);
    }

    void RankingsRowView::OnPointerClick(UnityEngine::EventSystems::PointerEventData*)
    {
        if (!_player.has_value() || !_selected) return;
        UIElements::PlayClickSound();
        _selected(*_player);
    }

    void RankingsRowView::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_player.has_value() && Animator && Background)
        {
            Animator->FadeColor(Background, LeaderboardStyle::WithAlpha(_highlighted ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground, 0.16f));
        }
    }

    void RankingsRowView::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_player.has_value() && Animator && Background)
        {
            Animator->FadeColor(Background, RestingBackgroundColor(), Core::Presentation::UIAnimator::Standard);
        }
    }

    void RankingsRowView::OnDestroy()
    {
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_flagBinding) _flagBinding->Dispose();
    }
}
