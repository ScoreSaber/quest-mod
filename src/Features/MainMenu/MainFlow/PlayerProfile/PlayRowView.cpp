#include "Features/MainMenu/MainFlow/PlayerProfile/PlayRowView.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreAgeFormatter.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/GameObject.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cctype>

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile, PlayRowView);

namespace ScoreSaber::Features::MainMenu::MainFlow::PlayerProfile
{
    using namespace ScoreSaber::Features::Leaderboards::UI;

    namespace
    {
        constexpr float LeftColumnX = -52.5f;
        constexpr float DeviceSpacing = 0.5f;
        constexpr float ChipHeight = 4.8f;
        constexpr float ChipFontSize = 3.2f;
        constexpr float ChipGap = 1.0f;
        constexpr float RightEdge = 57.2f;
        constexpr float CoverSize = 6.0f;
        constexpr float TextLeft = -39.2f;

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

    void PlayRowView::ctor()
    {
        INVOKE_CTOR();
    }

    void PlayRowView::Initialize(
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        LeaderboardDeviceIconService* deviceIcons,
        std::function<void(const Data::PlayerPlay&)> selected,
        std::function<void(const Data::PlayerPlay&)> mapSelected,
        Core::Presentation::UIAnimator* animator)
    {
        _selected = std::move(selected);
        _mapSelected = std::move(mapSelected);
        _deviceIcons = deviceIcons;
        Animator = animator;

        auto* root = RecycledRowChrome::InitializeContent(get_gameObject());
        Content = root;
        Background = RecycledRowChrome::InitializeHoverBackground(Content, materials);

        const auto boldItalic = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic));
        const auto boldItalicUnderline = static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic) | static_cast<int>(TMPro::FontStyles::Underline));

        _rankText = UIElements::CreateNumber(root, "Rank", {LeftColumnX, 2.3f}, {10.0f, 3.8f}, 3.3f, TMPro::TextAlignmentOptions::Center);
        _rankText->set_fontStyle(boldItalic);
        _ageText = UIElements::CreateText(root, "Age", {LeftColumnX, -0.3f}, {11.6f, 3.2f}, 2.4f, TMPro::TextAlignmentOptions::Capline);
        _ageText->set_fontStyle(TMPro::FontStyles::Italic);
        _ageText->set_color(LeaderboardStyle::Muted);
        _headsetImage = UIElements::CreateDeviceImage(root, "Headset", {3.6f, 1.8f});
        _leftControllerImage = UIElements::CreateDeviceImage(root, "LeftController", {2.2f, 1.7f});
        _rightControllerImage = UIElements::CreateDeviceImage(root, "RightController", {2.2f, 1.7f});

        auto* cover = UIElements::CreateImage(root, "Cover", {TextLeft - 1.6f - CoverSize * 0.5f, 0.0f}, {CoverSize, CoverSize});
        if (materials) cover->set_material(materials->RoundedImageMaterial());
        UIElements::Skew(cover);
        _coverBinding = std::make_unique<RemoteImageBinding>(cover, remoteImageService);

        _songText = UIElements::CreateText(root, "Song", {0.0f, 0.0f}, {0.0f, 0.0f}, 3.4f, TMPro::TextAlignmentOptions::CaplineLeft);
        _songText->set_fontStyle(boldItalic);
        _songText->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        _songText->set_raycastTarget(true);
        auto* songTarget = _songText->get_gameObject()->AddComponent<PointerTarget*>();
        songTarget->Clicked = [this]() { SongClicked(); };
        songTarget->Hovered = [this, boldItalic, boldItalicUnderline](bool hovered) {
            if (_songText)
            {
                _songText->set_fontStyle((hovered && _play.has_value()) ? boldItalicUnderline : boldItalic);
            }
        };
        _detailText = UIElements::CreateText(root, "Detail", {0.0f, 0.0f}, {0.0f, 0.0f}, 2.7f, TMPro::TextAlignmentOptions::CaplineLeft);
        _detailText->set_fontStyle(TMPro::FontStyles::Italic);
        _detailText->set_color(LeaderboardStyle::Muted);
        _detailText->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);

        _outcomeChip = std::make_unique<StatChip>(root, "Outcome", ChipHeight, ChipFontSize, 16.0f, TMPro::TextAlignmentOptions::Right);
        _accuracyChip = std::make_unique<StatChip>(root, "Accuracy", ChipHeight, ChipFontSize, 8.4f, TMPro::TextAlignmentOptions::Right);
        _ppChip = std::make_unique<StatChip>(root, "PP", ChipHeight, ChipFontSize, 10.6f, TMPro::TextAlignmentOptions::Right);
    }

    void PlayRowView::Bind(const Data::PlayerPlay& play)
    {
        _play = play;
        RecycledRowChrome::ResetBackground(Background, Animator, UnityEngine::Color::get_clear());
        if (_songText)
        {
            _songText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
        }
        const auto& score = play.score;
        const auto& board = play.leaderboard;

        if (_rankText)
        {
            _rankText->set_text(StringW(score.rank > 0 ? "#" + LeaderboardFormatting::Number(score.rank) : "\xE2\x80\x93"));
            _rankText->set_color(score.personalBest ? LeaderboardStyle::Foreground : LeaderboardStyle::Muted);
        }
        if (_ageText)
        {
            _ageText->set_text(StringW(ScoreDetails::ScoreAgeFormatter::FormatShortAgo(score.timeSet)));
        }
        ShowDevices(score);
        if (_coverBinding) _coverBinding->Load(board.coverImage);

        if (_songText)
        {
            std::string title = board.songSubName.empty()
                ? board.songName
                : fmt::format("{} <size=80%><color={}>{}</color></size>", board.songName, LeaderboardStyle::MutedHex, board.songSubName);
            _songText->set_text(StringW(title));
        }

        if (_detailText)
        {
            auto diff = board.BeatmapDifficulty();
            std::string diffLabel = LeaderboardStyle::DifficultyLabel(diff, board.CharacteristicName());
            std::string diffHex = LeaderboardStyle::ToHtmlRgb(LeaderboardStyle::Difficulty(diff));
            _detailText->set_text(StringW(fmt::format("<color={}>{}</color>  \xC2\xB7  {}  \xC2\xB7  {}",
                diffHex, diffLabel, board.songAuthorName, board.levelAuthorName)));
        }

        float x = RightEdge;
        bool hasPP = board.status == Data::LeaderboardStatus::Ranked && score.pp > 0.0;
        _ppChip->SetActive(hasPP);
        if (hasPP)
        {
            _ppChip->Set(LeaderboardFormatting::PP(score.pp), LeaderboardStyle::PP);
            x = PlaceChip(_ppChip.get(), x);
        }

        _accuracyChip->Set(LeaderboardFormatting::Percent(play.displayAccuracy * 100.0), LeaderboardStyle::Accuracy);
        x = PlaceChip(_accuracyChip.get(), x);

        bool cleared = score.playOutcome.empty() || EqualsIgnoreCase(score.playOutcome, "Clear");
        _outcomeChip->SetActive(!cleared);
        if (!cleared)
        {
            std::string_view verb = "Restarted";
            UnityEngine::Color color = LeaderboardStyle::Restart;
            if (EqualsIgnoreCase(score.playOutcome, "Fail"))
            {
                verb = "Failed";
                color = LeaderboardStyle::Negative;
            }
            else if (EqualsIgnoreCase(score.playOutcome, "Quit"))
            {
                verb = "Quit";
                color = LeaderboardStyle::Quit;
            }
            _outcomeChip->Set(fmt::format("{} at {}", verb, LeaderboardFormatting::Duration(score.playOutcomeTime.value_or(0.0))), color);
            x = PlaceChip(_outcomeChip.get(), x);
        }

        float textWidth = x - 1.0f - TextLeft;
        float preferredSongWidth = _songText ? _songText->GetPreferredValues(_songText->get_text()).x : 0.0f;
        float songWidth = preferredSongWidth > 0.0f ? std::min(preferredSongWidth + 0.8f, textWidth) : textWidth;
        PlaceText(_songText, songWidth, 1.4f);
        PlaceText(_detailText, textWidth, -1.8f);
    }

    void PlayRowView::ClearRow()
    {
        _play.reset();
        RecycledRowChrome::ResetBackground(Background, Animator, UnityEngine::Color::get_clear());
        if (_songText)
        {
            _songText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
        }
        if (_coverBinding) _coverBinding->Clear();
        RecycledRowChrome::ClearChrome(Content, Background, Animator);
    }

    void PlayRowView::OnPointerClick(UnityEngine::EventSystems::PointerEventData*)
    {
        if (!_play.has_value() || !_selected) return;
        UIElements::PlayClickSound();
        _selected(*_play);
    }

    void PlayRowView::SongClicked()
    {
        if (!_play.has_value() || !_mapSelected) return;
        UIElements::PlayClickSound();
        _mapSelected(*_play);
    }

    void PlayRowView::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_play.has_value() && get_isActiveAndEnabled() && Animator && Background)
        {
            Animator->FadeColor(Background, LeaderboardStyle::WithAlpha(LeaderboardStyle::Foreground, 0.14f));
        }
    }

    void PlayRowView::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_play.has_value() && get_isActiveAndEnabled() && Animator && Background)
        {
            Animator->FadeColor(Background, UnityEngine::Color::get_clear(), Core::Presentation::UIAnimator::Standard);
        }
    }

    void PlayRowView::OnDestroy()
    {
        if (_coverBinding) _coverBinding->Dispose();
    }

    void PlayRowView::ShowDevices(const Data::Score& score)
    {
        if (!_deviceIcons) return;
        _deviceIcons->ShowDevices(_headsetImage, _leftControllerImage, _rightControllerImage, score, true);
        float width = LeaderboardDeviceIconService::MeasureRow(_headsetImage, _leftControllerImage, _rightControllerImage, DeviceSpacing);
        LeaderboardDeviceIconService::LayOutRow(_headsetImage, _leftControllerImage, _rightControllerImage, LeftColumnX - width * 0.5f, -2.6f, DeviceSpacing);
    }

    void PlayRowView::PlaceText(HMUI::CurvedTextMeshPro* text, float width, float y)
    {
        if (!text) return;
        auto rect = text->get_rectTransform();
        rect->set_sizeDelta({width, 6.0f});
        rect->set_anchoredPosition({TextLeft + width * 0.5f, y});
    }

    float PlayRowView::PlaceChip(StatChip* chip, float right)
    {
        if (!chip) return right;
        chip->SetX(right - chip->Width() * 0.5f);
        return right - chip->Width() - ChipGap;
    }
}
