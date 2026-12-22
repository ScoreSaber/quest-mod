#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"

#include <algorithm>
#include <cmath>
#include <fmt/format.h>

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        enum PlayerRole : uint32_t
        {
            RankingTeam = 1u << 0,
            QualityAssuranceTeam = 1u << 1,
            NominationAssessmentTeam = 1u << 2,
            QualityAssuranceHead = 1u << 3,
            Developer = 1u << 4,
            Admin = 1u << 5,
            Supporter = 1u << 6,
            SupporterTier2 = 1u << 7,
            Contributor = 1u << 9,
            CommunityTeam = 1u << 10,
            ContentTeam = 1u << 11,
            QualityAssuranceRecruit = 1u << 12,
            RankingTeamRecruit = 1u << 13
        };

        int HexDigit(char c)
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        }

        uint8_t FloatToByte(float value)
        {
            int rounded = static_cast<int>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
            return static_cast<uint8_t>(std::clamp(rounded, 0, 255));
        }

        std::string AddCommas(int64_t value)
        {
            bool negative = value < 0;
            uint64_t absVal = negative ? static_cast<uint64_t>(-(value + 1)) + 1ULL : static_cast<uint64_t>(value);
            std::string raw = std::to_string(absVal);
            std::string out;
            out.reserve(raw.size() + raw.size() / 3 + (negative ? 1 : 0));
            if (negative)
            {
                out.push_back('-');
            }
            for (size_t i = 0; i < raw.size(); ++i)
            {
                if (i > 0 && (raw.size() - i) % 3 == 0)
                {
                    out.push_back(',');
                }
                out.push_back(raw[i]);
            }
            return out;
        }

        std::string FormatFixedWithCommas(double value)
        {
            if (!std::isfinite(value))
            {
                return "0.00";
            }
            bool negative = value < 0.0;
            double absVal = std::abs(value);
            std::string formatted = fmt::format("{:.2f}", absVal);
            size_t dot = formatted.find('.');
            std::string intPart = dot == std::string::npos ? formatted : formatted.substr(0, dot);
            std::string fracPart = dot == std::string::npos ? ".00" : formatted.substr(dot);

            std::string out;
            out.reserve(intPart.size() + intPart.size() / 3 + fracPart.size() + 1);
            if (negative && formatted != "0.00")
            {
                out.push_back('-');
            }
            for (size_t i = 0; i < intPart.size(); ++i)
            {
                if (i > 0 && (intPart.size() - i) % 3 == 0)
                {
                    out.push_back(',');
                }
                out.push_back(intPart[i]);
            }
            out += fracPart;
            return out;
        }

        std::string TrimTrailingZeros(std::string value)
        {
            if (value.find('.') == std::string::npos)
            {
                return value;
            }
            while (!value.empty() && value.back() == '0')
            {
                value.pop_back();
            }
            if (!value.empty() && value.back() == '.')
            {
                value.pop_back();
            }
            return value;
        }
    }

    namespace LeaderboardStyle
    {
        UnityEngine::Color Hex(std::string_view value)
        {
            if (!value.empty() && value[0] == '#')
            {
                value.remove_prefix(1);
            }
            if (value.size() != 6 && value.size() != 8)
            {
                return {1.0f, 1.0f, 1.0f, 1.0f};
            }

            auto byteAt = [&](size_t idx) -> float {
                int hi = HexDigit(value[idx]);
                int lo = HexDigit(value[idx + 1]);
                if (hi < 0 || lo < 0) return 1.0f;
                return static_cast<float>((hi << 4) | lo) / 255.0f;
            };

            float r = byteAt(0);
            float g = byteAt(2);
            float b = byteAt(4);
            float a = value.size() == 8 ? byteAt(6) : 1.0f;
            return {r, g, b, a};
        }

        UnityEngine::Color WithAlpha(UnityEngine::Color color, float alpha)
        {
            color.a = alpha;
            return color;
        }

        std::string ToHtmlRgb(UnityEngine::Color color)
        {
            return fmt::format("#{:02X}{:02X}{:02X}", FloatToByte(color.r), FloatToByte(color.g), FloatToByte(color.b));
        }

        std::string ToHtmlRgba(UnityEngine::Color color)
        {
            return fmt::format("#{:02X}{:02X}{:02X}{:02X}", FloatToByte(color.r), FloatToByte(color.g), FloatToByte(color.b), FloatToByte(color.a));
        }

        const UnityEngine::Color Background = Hex("#090B12");
        const UnityEngine::Color Panel = Hex("#141926E0");
        const UnityEngine::Color Foreground = Hex("#F4F6FA");
        const UnityEngine::Color Muted = Hex("#9CA8BC");
        const UnityEngine::Color Border = Hex("#3E4A60");
        const UnityEngine::Color Primary = Hex("#FFD20A");
        const UnityEngine::Color Accuracy = Hex("#E5B80B");
        const UnityEngine::Color PP = Hex("#847BFF");
        const UnityEngine::Color Positive = Hex("#16A34A");
        const UnityEngine::Color PositiveText = Hex("#22C55E");
        const UnityEngine::Color Negative = Hex("#EF4444");
        const UnityEngine::Color Quit = Hex("#F59E0B");
        const UnityEngine::Color Restart = Hex("#0EA5E9");
        const UnityEngine::Color Ranked = Hex("#10B981");
        const UnityEngine::Color RankedText = Hex("#4CE8A8");
        const UnityEngine::Color Qualified = Hex("#3EACE3");
        const UnityEngine::Color QualifiedText = Hex("#7DD3FC");
        const UnityEngine::Color Loved = Hex("#8F48DB");
        const UnityEngine::Color LovedText = Hex("#C4B5FD");
        const UnityEngine::Color LeftHand = Hex("#EF4444");
        const UnityEngine::Color RightHand = Hex("#3B82F6");
        const UnityEngine::Color PrimaryHover = Hex("#FFE666");
        const UnityEngine::Color Control = WithAlpha(UnityEngine::Color::get_white(), 0.24f);
        const UnityEngine::Color Disabled = WithAlpha(Muted, 0.4f);
        const UnityEngine::Color Separator = WithAlpha(UnityEngine::Color::get_white(), 0.14f);
        const UnityEngine::Color Surface = Hex("#FFFFFF14");
        const UnityEngine::Color Overlay = WithAlpha(Background, 0.93f);
        const UnityEngine::Color Card = Hex("#0E121CE8");
        const UnityEngine::Color Hairline = Hex("#FFFFFF24");
        const std::string MutedHex = ToHtmlRgb(Muted);

        UnityEngine::Color Difficulty(GlobalNamespace::BeatmapDifficulty difficulty)
        {
            switch (difficulty)
            {
                case GlobalNamespace::BeatmapDifficulty::Easy:
                    return Hex("#3CB371");
                case GlobalNamespace::BeatmapDifficulty::Normal:
                    return Hex("#59B0F4");
                case GlobalNamespace::BeatmapDifficulty::Hard:
                    return Hex("#FF6347");
                case GlobalNamespace::BeatmapDifficulty::Expert:
                    return Hex("#BF2A42");
                default:
                    return Loved;
            }
        }

        std::string DifficultyLabel(GlobalNamespace::BeatmapDifficulty difficulty, std::string_view characteristic)
        {
            std::string name;
            switch (difficulty)
            {
                case GlobalNamespace::BeatmapDifficulty::Easy:
                    name = "Easy";
                    break;
                case GlobalNamespace::BeatmapDifficulty::Normal:
                    name = "Normal";
                    break;
                case GlobalNamespace::BeatmapDifficulty::Hard:
                    name = "Hard";
                    break;
                case GlobalNamespace::BeatmapDifficulty::Expert:
                    name = "Expert";
                    break;
                case GlobalNamespace::BeatmapDifficulty::ExpertPlus:
                default:
                    name = "Expert+";
                    break;
            }
            return characteristic == "Standard" || characteristic.empty()
                ? name
                : fmt::format("{} {}", characteristic, name);
        }

        UnityEngine::Color PlayerNameFromPermissions(int permissions)
        {
            static const std::array<std::pair<uint32_t, UnityEngine::Color>, 11> roleColors = {{
                {Admin, Hex("#FF05DF")},
                {Developer, Hex("#C7DBF0")},
                {NominationAssessmentTeam, Hex("#FF006F")},
                {QualityAssuranceHead, Hex("#0B60EF")},
                {RankingTeam, Hex("#1ABC9C")},
                {RankingTeamRecruit, Hex("#107E69")},
                {QualityAssuranceTeam, Hex("#F50000")},
                {QualityAssuranceRecruit, Hex("#E18ABA")},
                {Contributor, Hex("#914FC9")},
                {CommunityTeam | ContentTeam, Hex("#58F50A")},
                {Supporter | SupporterTier2, Hex("#F46A58")}
            }};

            uint32_t roles = static_cast<uint32_t>(permissions);
            for (const auto& [mask, color] : roleColors)
            {
                if ((roles & mask) != 0)
                {
                    return color;
                }
            }
            return Foreground;
        }

        UnityEngine::Color PlayerName(const Data::Player& player)
        {
            return PlayerNameFromPermissions(player.permissions);
        }
    }

    namespace LeaderboardFormatting
    {
        std::string Number(int64_t value)
        {
            return AddCommas(value);
        }

        std::string PP(double value)
        {
            return FormatFixedWithCommas(value) + "pp";
        }

        std::string PPPill(double value)
        {
            return FormatFixedWithCommas(value) + "<size=68%><alpha=#B3> PP</size>";
        }

        std::string Percent(double value)
        {
            return fmt::format("{:.2f}%", std::isfinite(value) ? value : 0.0);
        }

        std::string Duration(double seconds)
        {
            int64_t total = static_cast<int64_t>(std::max(0.0, seconds));
            int64_t hours = total / 3600;
            int64_t minutes = (total % 3600) / 60;
            int64_t secs = total % 60;
            if (hours > 0)
            {
                return fmt::format("{}:{:02d}:{:02d}", hours, minutes, secs);
            }
            return fmt::format("{}:{:02d}", minutes, secs);
        }

        std::string Compact(int64_t value)
        {
            if (value >= 1'000'000'000)
            {
                return TrimTrailingZeros(fmt::format("{:.2f}", static_cast<double>(value) / 1'000'000'000.0)) + "B";
            }
            if (value >= 1'000'000)
            {
                return TrimTrailingZeros(fmt::format("{:.2f}", static_cast<double>(value) / 1'000'000.0)) + "M";
            }
            return AddCommas(value);
        }
    }
}
