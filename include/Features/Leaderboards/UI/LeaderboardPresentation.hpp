#pragma once

#include "Features/Players/Domain/Player.hpp"

#include <GlobalNamespace/BeatmapDifficulty.hpp>
#include <UnityEngine/Color.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace LeaderboardStyle
    {
        UnityEngine::Color Hex(std::string_view value);
        UnityEngine::Color WithAlpha(UnityEngine::Color color, float alpha);
        std::string ToHtmlRgb(UnityEngine::Color color);
        std::string ToHtmlRgba(UnityEngine::Color color);

        extern const UnityEngine::Color Background;
        extern const UnityEngine::Color Panel;
        extern const UnityEngine::Color Foreground;
        extern const UnityEngine::Color Muted;
        extern const UnityEngine::Color Border;
        extern const UnityEngine::Color Primary;
        extern const UnityEngine::Color Accuracy;
        extern const UnityEngine::Color PP;
        extern const UnityEngine::Color Positive;
        extern const UnityEngine::Color PositiveText;
        extern const UnityEngine::Color Negative;
        extern const UnityEngine::Color Quit;
        extern const UnityEngine::Color Restart;
        extern const UnityEngine::Color Ranked;
        extern const UnityEngine::Color RankedText;
        extern const UnityEngine::Color Qualified;
        extern const UnityEngine::Color QualifiedText;
        extern const UnityEngine::Color Loved;
        extern const UnityEngine::Color LovedText;
        extern const UnityEngine::Color LeftHand;
        extern const UnityEngine::Color RightHand;
        extern const UnityEngine::Color PrimaryHover;
        extern const UnityEngine::Color Control;
        extern const UnityEngine::Color Disabled;
        extern const UnityEngine::Color Separator;
        extern const UnityEngine::Color Surface;
        extern const UnityEngine::Color Overlay;
        extern const UnityEngine::Color Card;
        extern const UnityEngine::Color Hairline;
        extern const std::string MutedHex;

        UnityEngine::Color Difficulty(GlobalNamespace::BeatmapDifficulty difficulty);
        std::string DifficultyLabel(GlobalNamespace::BeatmapDifficulty difficulty, std::string_view characteristic);
        UnityEngine::Color PlayerName(const Data::Player& player);
        UnityEngine::Color PlayerNameFromPermissions(int permissions);
    }

    namespace LeaderboardFormatting
    {
        std::string Number(int64_t value);
        std::string PP(double value);
        std::string PPPill(double value);
        std::string Percent(double value);
        std::string Duration(double seconds);
        std::string Compact(int64_t value);
    }
}
