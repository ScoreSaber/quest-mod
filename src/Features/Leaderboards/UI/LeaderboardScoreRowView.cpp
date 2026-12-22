#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/LeaderboardScoreRowView.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreAgeFormatter.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <TMPro/TextOverflowModes.hpp>
#include <UnityEngine/GameObject.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, LeaderboardScoreRowView);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        constexpr float ChipHeight = 4.8f;
        constexpr float ChipFontSize = 3.25f;
        constexpr float SecondaryChipFontSize = 2.95f;
        constexpr float ChipGap = 1.5f;
        constexpr float RankRight = -36.2f;
        constexpr float ContentRight = 42.6f;
        constexpr float FlagSize = 3.2f;
        constexpr float AvatarSize = 4.8f;
        constexpr float DeviceGap = 1.4f;
        constexpr float DeviceSpacing = 0.5f;

        void ApplySeparatorStyle(HMUI::ImageView* target, UnityEngine::UI::Image* templateImg)
        {
            if (!target) return;
            if (templateImg)
            {
                target->set_sprite(templateImg->get_sprite() ? templateImg->get_sprite().ptr() : BSML::Utilities::ImageResources::GetWhitePixel());
                target->set_material(templateImg->get_material() ? templateImg->get_material().ptr() : BSML::Helpers::GetUINoGlowMat());
                target->set_type(templateImg->get_type());
                target->set_pixelsPerUnitMultiplier(templateImg->get_pixelsPerUnitMultiplier());
                target->set_fillCenter(templateImg->get_fillCenter());
                target->set_color(templateImg->get_color());
                if (auto* templateView = i2c::try_cast<HMUI::ImageView*>(templateImg))
                {
                    target->set_gradient(templateView->get_gradient());
                    target->set_color0(templateView->get_color0());
                    target->set_color1(templateView->get_color1());
                    target->_gradientDirection = templateView->_gradientDirection;
                }
                auto templateRect = templateImg->get_rectTransform();
                float height = templateRect ? templateRect->get_rect().get_height() : 0.0f;
                if (height <= 0.0f && templateRect)
                {
                    height = templateRect->get_sizeDelta().y;
                }
                if (height > 0.05f && height <= 1.5f)
                {
                    auto size = target->get_rectTransform()->get_sizeDelta();
                    target->get_rectTransform()->set_sizeDelta({size.x, height});
                }
                target->SetVerticesDirty();
            }
            else
            {
                target->set_sprite(BSML::Utilities::ImageResources::GetWhitePixel());
                target->set_color(LeaderboardStyle::WithAlpha(UnityEngine::Color::get_white(), 0.10f));
            }
        }

        void PlaceChip(StatChip* chip, bool active, float& right)
        {
            if (!active || !chip)
            {
                return;
            }
            chip->SetX(right - chip->Width() * 0.5f);
            right -= chip->Width() + ChipGap;
        }

        std::string FormatNameWithOutcome(const std::string& playerName, const Data::Score& value)
        {
            auto outcome = Core::Gameplay::FromString(value.playOutcome);
            std::string outcomeLabel;
            UnityEngine::Color outcomeColor;
            switch (outcome)
            {
                case Core::Gameplay::ScoreSaberPlayOutcome::Fail:
                    outcomeLabel = "Fail " + LeaderboardFormatting::Duration(value.playOutcomeTime.value_or(0.0));
                    outcomeColor = LeaderboardStyle::Negative;
                    break;
                case Core::Gameplay::ScoreSaberPlayOutcome::Quit:
                    outcomeLabel = "Quit " + LeaderboardFormatting::Duration(value.playOutcomeTime.value_or(0.0));
                    outcomeColor = LeaderboardStyle::Quit;
                    break;
                default:
                    outcomeLabel = "Restart " + LeaderboardFormatting::Duration(value.playOutcomeTime.value_or(0.0));
                    outcomeColor = LeaderboardStyle::Restart;
                    break;
            }

            std::string suffix = fmt::format("<color={}>\xC2\xB7 {}</color>", LeaderboardStyle::ToHtmlRgb(outcomeColor), outcomeLabel);
            return playerName.empty() ? suffix : fmt::format("{}  {}", playerName, suffix);
        }
    }

    void LeaderboardScoreRowView::ctor()
    {
        INVOKE_CTOR();
    }

    void LeaderboardScoreRowView::Initialize(
        Core::Configuration::SettingsService* settings,
        Core::Presentation::RemoteImageService* remoteImageService,
        Core::Presentation::ScoreSaberUIMaterials* materials,
        LeaderboardDeviceIconService* deviceIcons,
        std::function<void(const Data::ScoreMap&)> selected,
        std::function<void(const std::string&)> playerSelected,
        Core::Presentation::UIAnimator* animator,
        UnityEngine::UI::Image* separatorTemplate)
    {
        _settings = settings;
        _deviceIcons = deviceIcons;
        _selected = std::move(selected);
        _playerSelected = std::move(playerSelected);
        Animator = animator;

        auto* root = RecycledRowChrome::InitializeContent(get_gameObject());
        Content = root;
        Background = RecycledRowChrome::InitializeHoverBackground(Content, materials, 0.9f);

        _separator = UIElements::CreateImage(root, "Separator", {0.0f, -3.25f}, {86.0f, 0.15f});
        ApplySeparatorStyle(_separator, separatorTemplate);

        _rankText = UIElements::CreateNumber(root, "Rank", {RankRight - 4.2f, 0.0f}, {8.4f, 5.8f}, 3.4f, TMPro::TextAlignmentOptions::Right);
        _rankText->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
        _rankText->set_fontSizeMin(2.2f);
        _rankText->set_fontSizeMax(3.4f);
        _rankText->set_enableAutoSizing(true);

        _flagImage = UIElements::CreateImage(root, "Flag", {0.0f, 0.0f}, {FlagSize, FlagSize});
        _flagImage->set_preserveAspect(true);
        UIElements::Skew(_flagImage);
        _flagBinding = std::make_unique<RemoteImageBinding>(_flagImage, remoteImageService);

        _avatarImage = UIElements::CreateAvatar(root, {0.0f, 0.0f}, AvatarSize);
        _avatarBinding = std::make_unique<RemoteImageBinding>(_avatarImage, remoteImageService, nullptr, true);

        _nameText = UIElements::CreateText(root, "PlayerName", {0.0f, 0.0f}, {29.0f, 5.8f}, 3.4f, TMPro::TextAlignmentOptions::CaplineLeft);
        _nameText->set_fontStyle(TMPro::FontStyles::Italic);
        _nameText->set_overflowMode(TMPro::TextOverflowModes::Ellipsis);
        _nameText->set_raycastTarget(true);
        SafePtrUnity<LeaderboardScoreRowView> self(this);
        auto* nameTarget = _nameText->get_gameObject()->AddComponent<PointerTarget*>();
        nameTarget->Clicked = [self]() {
            if (self) self->NameClicked();
        };
        nameTarget->Hovered = [self](bool hovered) {
            if (self && self->_nameText)
            {
                self->_nameText->set_fontStyle((hovered && self->_score.has_value())
                    ? static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Italic) | static_cast<int>(TMPro::FontStyles::Underline))
                    : TMPro::FontStyles::Italic);
            }
        };

        _headsetImage = UIElements::CreateDeviceImage(root, "Headset", {4.2f, 2.1f});
        _leftControllerImage = UIElements::CreateDeviceImage(root, "LeftController", {2.6f, 2.0f});
        _rightControllerImage = UIElements::CreateDeviceImage(root, "RightController", {2.6f, 2.0f});

        _modifiersChip = std::make_unique<StatChip>(root, "Modifiers", ChipHeight, SecondaryChipFontSize, std::nullopt, TMPro::TextAlignmentOptions::Center, 10.8f);
        _ageChip = std::make_unique<StatChip>(root, "ScoreAge", ChipHeight, SecondaryChipFontSize, 4.6f, TMPro::TextAlignmentOptions::Left);
        _scoreChip = std::make_unique<StatChip>(root, "Score", ChipHeight, ChipFontSize, 10.6f, TMPro::TextAlignmentOptions::Right);
        _accuracyChip = std::make_unique<StatChip>(root, "Accuracy", ChipHeight, ChipFontSize, 8.6f, TMPro::TextAlignmentOptions::Right);
        _ppChip = std::make_unique<StatChip>(root, "PP", ChipHeight, ChipFontSize, 10.0f, TMPro::TextAlignmentOptions::Right);
        _comboChip = std::make_unique<StatChip>(root, "Combo", ChipHeight, ChipFontSize, 4.6f, TMPro::TextAlignmentOptions::Center);
    }

    void LeaderboardScoreRowView::Bind(const Data::ScoreMap& score, bool ranked, bool highlighted, bool showSeparator, std::optional<int> rankOverride, bool showBackground)
    {
        using Data::Private::LeaderboardElement;
        const auto& value = score.score;
        auto outcome = Core::Gameplay::FromString(value.playOutcome);
        _score = score;
        _highlighted = highlighted;
        _restingBackgroundColor = highlighted
            ? LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.1f)
            : (showBackground ? LeaderboardStyle::Surface : UnityEngine::Color::get_clear());
        RecycledRowChrome::ResetBackground(Background, Animator, _restingBackgroundColor);
        if (_separator) _separator->get_gameObject()->SetActive(showSeparator);
        if (_nameText)
        {
            _nameText->set_fontStyle(TMPro::FontStyles::Italic);
            bool hasPlayerId = value.leaderboardPlayerInfo.id.has_value() && !value.leaderboardPlayerInfo.id->empty();
            _nameText->set_raycastTarget(hasPlayerId);
        }

        int rank = rankOverride.value_or(value.rank);
        if (_rankText)
        {
            _rankText->set_text(StringW("#" + LeaderboardFormatting::Number(rank)));
            _rankText->set_color(highlighted ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground);
        }
        if (_nameText)
        {
            std::string nameUtf8 = Paper::StringConvert::from_utf16(value.leaderboardPlayerInfo.name.value_or(u""));
            std::string displayName = score.isPlayerPlayHistory && outcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear
                ? FormatNameWithOutcome(nameUtf8, value)
                : nameUtf8;
            _nameText->set_text(StringW(displayName));
            _nameText->set_color(highlighted ? LeaderboardStyle::Primary : LeaderboardStyle::PlayerNameFromPermissions(value.leaderboardPlayerInfo.permissions.value_or(0)));
        }

        bool showFlag = _settings->Shows(LeaderboardElement::Flags);
        bool showAvatar = _settings->Shows(LeaderboardElement::Avatars);
        bool showDevices = _settings->Shows(LeaderboardElement::Devices);
        if (_flagBinding) _flagBinding->Load(showFlag ? Core::Api::ScoreSaberUrls::Flag(value.leaderboardPlayerInfo.country.value_or("")) : "");
        if (_avatarBinding) _avatarBinding->Load(showAvatar ? value.leaderboardPlayerInfo.profilePicture : "");
        if (_deviceIcons) _deviceIcons->ShowDevices(_headsetImage, _leftControllerImage, _rightControllerImage, value, showDevices);

        bool hasModifiers = _settings->Shows(LeaderboardElement::Modifiers) && !value.modifiers.empty();
        _modifiersChip->SetActive(hasModifiers);
        if (hasModifiers)
        {
            _modifiersChip->Set(value.modifiers, LeaderboardStyle::Qualified);
        }

        bool hasAge = _settings->Shows(LeaderboardElement::ScoreAge);
        _ageChip->SetActive(hasAge);
        if (hasAge)
        {
            _ageChip->Set(ScoreDetails::ScoreAgeFormatter::FormatCompactAge(value.timeSet), LeaderboardStyle::Muted);
        }

        bool hasScore = _settings->Shows(LeaderboardElement::Score);
        _scoreChip->SetActive(hasScore);
        if (hasScore)
        {
            _scoreChip->Set(LeaderboardFormatting::Number(value.modifiedScore), LeaderboardStyle::Foreground);
        }

        bool hasPP = ranked && _settings->Shows(LeaderboardElement::PP) && value.pp > 0.0;
        _ppChip->SetActive(hasPP);
        if (hasPP)
        {
            _ppChip->Set(LeaderboardFormatting::PP(value.pp), LeaderboardStyle::PP);
        }

        bool hasAccuracy = _settings->Shows(LeaderboardElement::Accuracy);
        _accuracyChip->SetActive(hasAccuracy);
        if (hasAccuracy)
        {
            _accuracyChip->Set(LeaderboardFormatting::Percent(score.accuracy), LeaderboardStyle::Accuracy);
        }

        bool hasCombo = _settings->Shows(LeaderboardElement::Combo);
        _comboChip->SetActive(hasCombo);
        if (hasCombo)
        {
            if (value.maxCombo == 0 && (!score.isPlayerPlayHistory || (value.missedNotes == 0 && value.badCuts == 0)))
            {
                _comboChip->Set("-", LeaderboardStyle::Muted);
            }
            else if (value.fullCombo && outcome == Core::Gameplay::ScoreSaberPlayOutcome::Clear)
            {
                _comboChip->Set("FC", LeaderboardStyle::PositiveText);
            }
            else
            {
                int mistakes = value.missedNotes + value.badCuts;
                _comboChip->Set(
                    mistakes > 0 ? "x " + LeaderboardFormatting::Number(mistakes) : "FC",
                    mistakes > 0 ? LeaderboardStyle::Negative : LeaderboardStyle::PositiveText);
            }
        }

        LayOut(showFlag, showAvatar, showDevices, hasModifiers, hasAge, hasScore, hasAccuracy, hasPP, hasCombo);
    }

    void LeaderboardScoreRowView::LayOut(bool showFlag, bool showAvatar, bool showDevices, bool hasModifiers, bool hasAge, bool hasScore, bool hasAccuracy, bool hasPP, bool hasCombo)
    {
        float x = RankRight;
        if (showAvatar && _avatarImage)
        {
            x += 1.2f;
            _avatarImage->get_rectTransform()->set_anchoredPosition({x + AvatarSize * 0.5f, 0.0f});
            x += AvatarSize;
        }
        if (showFlag && _flagImage)
        {
            x += 1.0f;
            _flagImage->get_rectTransform()->set_anchoredPosition({x + FlagSize * 0.5f, 0.0f});
            x += FlagSize;
        }

        float nameLeft = x + 1.1f;
        float chipsLeft = ContentRight;
        PlaceChip(_ageChip.get(), hasAge, chipsLeft);
        PlaceChip(_comboChip.get(), hasCombo, chipsLeft);
        PlaceChip(_ppChip.get(), hasPP, chipsLeft);
        PlaceChip(_accuracyChip.get(), hasAccuracy, chipsLeft);
        PlaceChip(_scoreChip.get(), hasScore, chipsLeft);
        PlaceChip(_modifiersChip.get(), hasModifiers, chipsLeft);

        float rowWidth = showDevices ? LeaderboardDeviceIconService::MeasureRow(_headsetImage, _leftControllerImage, _rightControllerImage, DeviceSpacing) : 0.0f;
        float devicesWidth = rowWidth > 0.0f ? DeviceGap + rowWidth : 0.0f;
        float available = std::max(6.0f, chipsLeft - 2.4f - nameLeft - devicesWidth);

        float nameWidth = available;
        if (_nameText)
        {
            float preferred = _nameText->GetPreferredValues(_nameText->get_text()).x;
            nameWidth = preferred > 0.0f ? std::min(preferred + 0.4f, available) : available;
            auto nameRect = _nameText->get_rectTransform();
            nameRect->set_sizeDelta({nameWidth, 5.8f});
            nameRect->set_anchoredPosition({nameLeft + nameWidth * 0.5f, 0.0f});
        }

        if (rowWidth > 0.0f)
        {
            LeaderboardDeviceIconService::LayOutRow(_headsetImage, _leftControllerImage, _rightControllerImage, nameLeft + nameWidth + DeviceGap, 0.0f, DeviceSpacing);
        }
    }

    void LeaderboardScoreRowView::ClearRow()
    {
        _restingBackgroundColor = UnityEngine::Color::get_clear();
        RecycledRowChrome::ResetBackground(Background, Animator, UnityEngine::Color::get_clear());
        if (_nameText) _nameText->set_fontStyle(TMPro::FontStyles::Italic);
        _score.reset();
        _highlighted = false;
        if (_avatarBinding) _avatarBinding->Clear();
        if (_flagBinding) _flagBinding->Clear();
        RecycledRowChrome::ClearChrome(Content, Background, Animator);
    }

    void LeaderboardScoreRowView::OnPointerClick(UnityEngine::EventSystems::PointerEventData*)
    {
        if (!_score.has_value() || !_selected)
        {
            return;
        }
        UIElements::PlayClickSound();
        _selected(*_score);
    }

    void LeaderboardScoreRowView::NameClicked()
    {
        if (!_score.has_value() || !_playerSelected)
        {
            return;
        }
        UIElements::PlayClickSound();
        if (auto id = _score->score.leaderboardPlayerInfo.id; id.has_value() && !id->empty())
        {
            _playerSelected(*id);
        }
    }

    void LeaderboardScoreRowView::OnPointerEnter(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_score.has_value() && Animator && Background)
        {
            Animator->FadeColor(Background, LeaderboardStyle::WithAlpha(_highlighted ? LeaderboardStyle::Primary : LeaderboardStyle::Foreground, 0.16f));
        }
    }

    void LeaderboardScoreRowView::OnPointerExit(UnityEngine::EventSystems::PointerEventData*)
    {
        if (_score.has_value() && Animator && Background)
        {
            Animator->FadeColor(Background, _restingBackgroundColor, Core::Presentation::UIAnimator::Standard);
        }
    }

    void LeaderboardScoreRowView::OnDestroy()
    {
        if (_avatarBinding) _avatarBinding->Dispose();
        if (_flagBinding) _flagBinding->Dispose();
    }
}
