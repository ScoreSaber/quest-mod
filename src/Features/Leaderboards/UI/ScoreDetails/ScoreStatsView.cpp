#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreStatsView.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/UI/Image.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <string>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    namespace
    {
        constexpr int GridColumns = 4;
        constexpr int GridRows = 3;
        constexpr float ChipHeight = 4.2f;
        constexpr float ChipFontSize = 2.75f;
        constexpr float ChipGap = 0.8f;
        constexpr float DefaultChipAreaWidth = 84.0f;

        std::string Tabular(std::string_view number)
        {
            std::string out;
            out.reserve(number.size() + 32);
            bool inDigits = false;
            for (char c : number)
            {
                bool isDigit = std::isdigit(static_cast<unsigned char>(c)) != 0;
                if (isDigit && !inDigits)
                {
                    out += "<mspace=0.47em>";
                    inDigits = true;
                }
                else if (!isDigit && inDigits)
                {
                    out += "</mspace>";
                    inDigits = false;
                }
                out.push_back(c);
            }
            if (inDigits)
            {
                out += "</mspace>";
            }
            return out;
        }

        std::string TrimZeros(std::string value)
        {
            if (value.find('.') == std::string::npos) return value;
            while (!value.empty() && value.back() == '0') value.pop_back();
            if (!value.empty() && value.back() == '.') value.pop_back();
            return value;
        }
    }

    class HandAccuracyView
    {
      public:
        static constexpr float RingSize = 14.2f;
        static constexpr float RingY = 3.0f;
        static constexpr float ScoreFontSize = 3.6f;
        static constexpr float PercentFontSize = 3.15f;

        HandAccuracyView(UnityEngine::RectTransform* parent, std::string_view label, float x, UnityEngine::Color color,
                         UnityEngine::Sprite* ring, float outerSide,
                         Core::Presentation::UIAnimator* animator)
            : _animator(animator)
            , _state(std::make_shared<DisplayState>())
        {
            auto* track = UIElements::CreateImage(parent, "Track", {x, RingY}, {RingSize, RingSize});
            track->set_sprite(ring);
            track->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.16f));
            track->set_raycastTarget(true);

            auto* fill = UIElements::CreateImage(parent, "Fill", {x, RingY}, {RingSize, RingSize});
            fill->set_sprite(ring);
            fill->set_color(color);
            fill->set_type(UnityEngine::UI::Image::Type::Filled);
            fill->set_fillMethod(UnityEngine::UI::Image::FillMethod::Radial360);
            fill->set_fillOrigin(static_cast<int>(UnityEngine::UI::Image::Origin360::Top));
            fill->set_fillClockwise(true);
            _fill = fill;

            auto* score = UIElements::CreateNumber(parent, "Score", {x, RingY + 0.8f}, {RingSize, 4.0f}, ScoreFontSize, TMPro::TextAlignmentOptions::Center);
            score->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            _state->score = score;

            auto* outOf = UIElements::CreateText(parent, "OutOf", {x, RingY - 2.3f}, {RingSize, 2.6f}, 2.15f, TMPro::TextAlignmentOptions::Center);
            outOf->set_fontStyle(TMPro::FontStyles::Italic);
            outOf->set_text("/ 115");
            outOf->set_color(LeaderboardStyle::Muted);
            _state->outOf = outOf;

            auto state = _state;
            auto* hoverTarget = track->get_gameObject()->AddComponent<PointerTarget*>();
            hoverTarget->Hovered = [state](bool hovered) {
                if (state->hovered == hovered) return;
                state->hovered = hovered;
                state->UpdateDisplay();
            };

            float cutsX = x + outerSide * (RingSize * 0.5f + 4.9f);
            auto alignment = outerSide < 0.0f ? TMPro::TextAlignmentOptions::Right : TMPro::TextAlignmentOptions::Left;
            constexpr float cutYs[3] = {6.0f, 3.0f, 0.0f};
            for (int i = 0; i < 3; ++i)
            {
                auto* cut = UIElements::CreateNumber(parent, "Cut", {cutsX, RingY + cutYs[i] - 3.0f}, {8.4f, 3.0f}, 2.7f, alignment);
                cut->set_fontStyle(TMPro::FontStyles::Italic);
                cut->set_color(LeaderboardStyle::Muted);
                _cuts[i] = cut;
            }

            auto* name = UIElements::CreateText(parent, "Hand", {x, -5.6f}, {RingSize + 4.0f, 2.6f}, 2.45f, TMPro::TextAlignmentOptions::Center);
            name->set_fontStyle(TMPro::FontStyles::Italic);
            name->set_text(StringW(label));
            name->set_color(LeaderboardStyle::Muted);

            _timeDependence = std::make_unique<StatChip>(parent, "TimeDependence", 3.6f, 2.5f);
            _timeDependence->SetPosition({x, -8.4f});
        }

        void Set(double accuracy, const std::vector<double>& averageCut, double timeDependence)
        {
            _state->hovered = false;
            _state->currentAccuracy = 0.0;
            float clamped = std::min(static_cast<float>(accuracy) / 115.0f, 1.0f);
            float fillTarget = 1.0f - std::pow(1.0f - std::max(0.0f, clamped), 0.8f);
            if (_animator && _fill && _state->score)
            {
                SafePtrUnity<HMUI::ImageView> fillImg(_fill.ptr());
                auto state = _state;
                _animator->Count(_fill.ptr(), "fill", 0.0, accuracy, [fillImg, state, accuracy, fillTarget](double value) {
                    state->currentAccuracy = value;
                    if (fillImg) fillImg->set_fillAmount(accuracy > 0.0 ? fillTarget * static_cast<float>(value / accuracy) : 0.0f);
                    state->UpdateDisplay();
                }, 0.9f);
            }
            for (size_t i = 0; i < 3; ++i)
            {
                if (_cuts[i])
                {
                    _cuts[i]->set_text(i < averageCut.size()
                        ? StringW(Tabular(fmt::format("{:.2f}", averageCut[i])))
                        : StringW("\xE2\x80\x93"));
                }
            }
            if (_timeDependence && _fill)
            {
                _timeDependence->SetLabelled("TD", fmt::format("{:.3f}", timeDependence), _fill->get_color());
            }
        }

      private:
        struct DisplayState
        {
            SafePtrUnity<HMUI::CurvedTextMeshPro> score;
            SafePtrUnity<HMUI::CurvedTextMeshPro> outOf;
            double currentAccuracy = 0.0;
            bool hovered = false;

            void UpdateDisplay() const
            {
                if (!score || !outOf) return;
                if (hovered)
                {
                    score->set_fontSize(PercentFontSize);
                    score->set_text(StringW(LeaderboardFormatting::Percent(currentAccuracy / 115.0 * 100.0)));
                    outOf->set_text("FC acc");
                }
                else
                {
                    score->set_fontSize(ScoreFontSize);
                    score->set_text(StringW(fmt::format("{:.2f}", currentAccuracy)));
                    outOf->set_text("/ 115");
                }
            }
        };

        SafePtrUnity<HMUI::ImageView> _fill;
        std::array<SafePtrUnity<HMUI::CurvedTextMeshPro>, 3> _cuts;
        std::unique_ptr<StatChip> _timeDependence;
        SafePtr<Core::Presentation::UIAnimator> _animator;
        std::shared_ptr<DisplayState> _state;
    };

    ScoreStatsView::ScoreStatsView(
        UnityEngine::RectTransform* hands, UnityEngine::RectTransform* chips, UnityEngine::Sprite* ring,
        Core::Presentation::ScoreSaberUIMaterials* materials, Core::Presentation::UIAnimator* animator)
        : _animator(animator)
    {
        auto* handsRoot = UIElements::CreateFreeRect(hands, "Hands");
        _left = std::make_unique<HandAccuracyView>(handsRoot, "Left hand", -26.2f, LeaderboardStyle::LeftHand, ring, -1.0f, animator);
        _right = std::make_unique<HandAccuracyView>(handsRoot, "Right hand", 26.2f, LeaderboardStyle::RightHand, ring, 1.0f, animator);

        constexpr float cellWidth = 6.3f;
        constexpr float cellHeight = 4.1f;
        constexpr float cellGap = 0.45f;
        for (int i = 0; i < GridColumns * GridRows; ++i)
        {
            int column = i % GridColumns;
            int row = i / GridColumns;
            UnityEngine::Vector2 position {
                (static_cast<float>(column) - (GridColumns - 1) * 0.5f) * (cellWidth + cellGap),
                -(static_cast<float>(row) - (GridRows - 1) * 0.5f) * (cellHeight + cellGap)
            };
            auto* background = UIElements::CreateImage(handsRoot, "Cell", position, {cellWidth, cellHeight});
            if (materials) materials->ConfigureRoundedRect(background, 0.45f);
            UIElements::Skew(background);
            auto* text = UIElements::CreateNumber(background->get_rectTransform(), "CellScore", {0.0f, 0.0f}, {cellWidth, cellHeight}, 2.55f, TMPro::TextAlignmentOptions::Center);
            text->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
            _cells[i].first = background;
            _cells[i].second = text;
        }

        _chipArea = UIElements::CreateFreeRect(chips, "Chips");
        _chips.reserve(8);
        for (int i = 0; i < 8; ++i)
        {
            _chips.push_back(std::make_unique<StatChip>(_chipArea.ptr(), "Stat", ChipHeight, ChipFontSize));
        }
    }

    ScoreStatsView::~ScoreStatsView() = default;

    float ScoreStatsView::Set(const Core::Api::Generated::ScoreStatsResponse& stats, bool fullCombo)
    {
        if (_left) _left->Set(stats.AccLeft, stats.LeftAverageCut, stats.LeftTimeDependence);
        if (_right) _right->Set(stats.AccRight, stats.RightAverageCut, stats.RightTimeDependence);

        if (_animator)
        {
            std::vector<UnityEngine::Component*> targets;
            targets.reserve(_cells.size());
            for (const auto& [bg, _] : _cells)
            {
                if (bg) targets.push_back(bg.ptr());
            }
            _animator->SettleAll(targets, 0.12f, 0.022f);
        }

        SetGrid(stats.GridCutDetails.Grid);
        return SetChips(stats, fullCombo);
    }

    void ScoreStatsView::SetGrid(const std::vector<Core::Api::Generated::ScoreStatsResponseGridCutDetailsGridItem>& grid)
    {
        double minVal = std::numeric_limits<double>::max();
        double maxVal = std::numeric_limits<double>::lowest();
        size_t count = std::min(grid.size(), _cells.size());
        for (size_t i = 0; i < count; ++i)
        {
            if (grid[i].Count > 0.0)
            {
                minVal = std::min(minVal, grid[i].AvgScore);
                maxVal = std::max(maxVal, grid[i].AvgScore);
            }
        }

        double range = maxVal > minVal ? maxVal - minVal : 1.0;
        for (size_t i = 0; i < _cells.size(); ++i)
        {
            auto& [bg, text] = _cells[i];
            if (!bg || !text) continue;
            if (i >= grid.size() || grid[i].Count <= 0.0)
            {
                bg->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Border, 0.25f));
                text->set_text("\xE2\x80\x93");
                text->set_color(LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.5f));
                continue;
            }
            float weight = static_cast<float>((grid[i].AvgScore - minVal) / range);
            bg->set_color({(180.0f - weight * 130.0f) / 255.0f, (80.0f + weight * 120.0f) / 255.0f, (80.0f - weight * 30.0f) / 255.0f, 0.85f});
            text->set_text(StringW(fmt::format("{:.1f}", grid[i].AvgScore)));
            text->set_color(UnityEngine::Color::get_white());
        }
    }

    float ScoreStatsView::SetChips(const Core::Api::Generated::ScoreStatsResponse& stats, bool fullCombo)
    {
        struct Entry { std::string label; std::string value; UnityEngine::Color accent; };
        std::vector<Entry> entries;

        auto handPair = [&](const char* label, double left, double right, UnityEngine::Color accent) {
            if (left + right > 0.0)
            {
                entries.push_back({label, fmt::format("{:.0f}L / {:.0f}R", left, right), accent});
            }
        };

        handPair("Misses", stats.LeftMiss, stats.RightMiss, LeaderboardStyle::Negative);
        handPair("Bad cuts", stats.LeftBadCuts, stats.RightBadCuts, LeaderboardStyle::Negative);
        handPair("Bombs", stats.LeftBombs, stats.RightBombs, LeaderboardStyle::Negative);
        if (!fullCombo)
        {
            entries.push_back({"FC acc", LeaderboardFormatting::Percent(stats.FcAcc * 100.0), LeaderboardStyle::Accuracy});
        }
        if (stats.Max115Streak.has_value())
        {
            entries.push_back({"115 streak", fmt::format("{:.0f}", *stats.Max115Streak), LeaderboardStyle::Border});
        }
        if (stats.JumpDistance > 0.0)
        {
            entries.push_back({"Jump distance", TrimZeros(fmt::format("{:.2f}", stats.JumpDistance)) + "m", LeaderboardStyle::Border});
        }
        entries.push_back({"Pauses", fmt::format("{:.0f}", stats.PauseCount), LeaderboardStyle::Border});
        if (stats.PauseCount > 0.0)
        {
            entries.push_back({"Paused", LeaderboardFormatting::Duration(stats.PauseTotalDurationSeconds), LeaderboardStyle::Border});
        }

        size_t shown = std::min(entries.size(), _chips.size());
        for (size_t i = 0; i < _chips.size(); ++i)
        {
            bool active = i < shown;
            if (!active && _animator && _chips[i]->Root())
            {
                _animator->Kill(_chips[i]->Root(), "settle");
            }
            _chips[i]->SetActive(active);
            if (active)
            {
                _chips[i]->SetLabelled(entries[i].label, entries[i].value, entries[i].accent);
            }
        }

        float height = LayOutChips(shown);
        if (_animator)
        {
            for (size_t i = 0; i < shown; ++i)
            {
                _animator->Settle(_chips[i]->Root(), 0.3f + static_cast<float>(i) * Core::Presentation::UIAnimator::Step);
            }
        }
        return height;
    }

    float ScoreStatsView::LayOutChips(size_t count)
    {
        if (count == 0 || !_chipArea)
        {
            return 0.0f;
        }

        float width = _chipArea->get_rect().get_width();
        if (width <= 0.0f)
        {
            auto parent = _chipArea->get_parent();
            auto* layout = parent ? parent->GetComponent<UnityEngine::UI::LayoutElement*>() : nullptr;
            width = (layout && layout->get_preferredWidth() > 0.0f) ? layout->get_preferredWidth() : DefaultChipAreaWidth;
        }

        std::vector<std::vector<StatChip*>> rows(1);
        float rowWidth = 0.0f;
        for (size_t i = 0; i < count; ++i)
        {
            StatChip* chip = _chips[i].get();
            if (!rows.back().empty() && rowWidth + ChipGap + chip->Width() > width)
            {
                rows.emplace_back();
                rowWidth = 0.0f;
            }
            rowWidth += (rows.back().empty() ? 0.0f : ChipGap) + chip->Width();
            rows.back().push_back(chip);
        }

        float top = static_cast<float>(rows.size() - 1) * (ChipHeight + ChipGap) * 0.5f;
        for (size_t r = 0; r < rows.size(); ++r)
        {
            float total = ChipGap * static_cast<float>(rows[r].size() - 1);
            for (StatChip* chip : rows[r]) total += chip->Width();
            float x = -total * 0.5f;
            for (StatChip* chip : rows[r])
            {
                chip->SetPosition({x + chip->Width() * 0.5f, top - static_cast<float>(r) * (ChipHeight + ChipGap)});
                x += chip->Width() + ChipGap;
            }
        }

        return static_cast<float>(rows.size()) * ChipHeight + static_cast<float>(rows.size() - 1) * ChipGap;
    }
}
