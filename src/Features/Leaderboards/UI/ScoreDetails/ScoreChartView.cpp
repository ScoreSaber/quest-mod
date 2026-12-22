#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/ScoreChartView.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include <TMPro/TextAlignmentOptions.hpp>
#include <UnityEngine/GameObject.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    namespace
    {
        constexpr size_t MaxPoints = 160;
        constexpr float PlotLeft = -31.2f;
        constexpr float PlotRight = 41.0f;
        constexpr float PlotBottom = -4.6f;
        constexpr float PlotTop = 7.2f;
        constexpr int GridLines = 3;
    }

    ScoreChartView::ScoreChartView(UnityEngine::RectTransform* stack, Core::Presentation::UIAnimator* animator)
        : _animator(animator)
    {
        auto* root = UIElements::CreateFreeRect(stack, "Chart");
        float plotWidth = PlotRight - PlotLeft;
        float plotHeight = PlotTop - PlotBottom;
        UnityEngine::Vector2 plotCentre {(PlotLeft + PlotRight) * 0.5f, (PlotBottom + PlotTop) * 0.5f};

        for (int i = 0; i < GridLines; ++i)
        {
            float y = PlotBottom + plotHeight * static_cast<float>(i) / static_cast<float>(GridLines - 1);
            auto* label = UIElements::CreateNumber(root, "ValueLabel", {PlotLeft - 5.1f, y}, {9.2f, 3.0f}, 2.4f, TMPro::TextAlignmentOptions::Right);
            label->set_color(LeaderboardStyle::Muted);
            _valueLabels[i] = label;
        }

        _graphic = UIElements::CreateRect(root, "Line", plotCentre, {plotWidth, plotHeight})->get_gameObject()->AddComponent<LineChartGraphic*>();
        _startLabel = UIElements::CreateNumber(root, "Start", {PlotLeft + 4.6f, PlotBottom - 2.3f}, {9.2f, 2.8f}, 2.4f, TMPro::TextAlignmentOptions::Left);
        _endLabel = UIElements::CreateNumber(root, "End", {PlotRight - 4.6f, PlotBottom - 2.3f}, {9.2f, 2.8f}, 2.4f, TMPro::TextAlignmentOptions::Right);
        _startLabel->set_color(LeaderboardStyle::Muted);
        _endLabel->set_color(LeaderboardStyle::Muted);
    }

    void ScoreChartView::Set(const Core::Api::Generated::ScoreStatsResponse& stats)
    {
        _stats = stats;
        Render();
    }

    void ScoreChartView::ShowHands(bool hands)
    {
        if (_showingHands == hands)
        {
            return;
        }
        _showingHands = hands;
        Render();
    }

    void ScoreChartView::Render()
    {
        if (!_stats.has_value() || !_graphic)
        {
            return;
        }

        if (_startLabel) _startLabel->set_text(StringW(LeaderboardFormatting::Duration(0.0)));
        if (_endLabel) _endLabel->set_text(StringW(LeaderboardFormatting::Duration(_stats->EndTime)));

        if (_animator)
        {
            SafePtrUnity<LineChartGraphic> graphic(_graphic.ptr());
            _animator->Tween(_graphic.ptr(), "reveal", 0.0f, 1.0f, 0.75f, [graphic](float v) {
                if (graphic) graphic->SetReveal(v);
            }, GlobalNamespace::EaseType::OutCubic);
        }

        if (_showingHands)
        {
            Plot(
                [](double v) { return fmt::format("{:.1f}", v); },
                115.0,
                {
                    {&_stats->AccuracyTimeline.Left.Actual, LeaderboardStyle::LeftHand, false},
                    {&_stats->AccuracyTimeline.Right.Actual, LeaderboardStyle::RightHand, false}
                });
        }
        else
        {
            Plot(
                [](double v) { return fmt::format("{:.1f}%", v * 100.0); },
                1.0,
                {
                    {&_stats->ScoreGraph, LeaderboardStyle::Accuracy, true}
                });
        }
    }

    void ScoreChartView::Plot(const std::function<std::string(double)>& format, double ceiling, const std::vector<InputSeries>& series)
    {
        std::vector<std::vector<double>> sampled;
        sampled.reserve(series.size());
        double minVal = std::numeric_limits<double>::max();
        double maxVal = std::numeric_limits<double>::lowest();
        bool any = false;

        for (const auto& entry : series)
        {
            std::vector<double> vals = entry.values ? Sample(*entry.values) : std::vector<double>{};
            for (double v : vals)
            {
                if (!std::isfinite(v)) continue;
                any = true;
                minVal = std::min(minVal, v);
                maxVal = std::max(maxVal, v);
            }
            sampled.push_back(std::move(vals));
        }

        if (!any)
        {
            _graphic->SetSeries({});
            for (auto& label : _valueLabels)
            {
                if (label) label->set_text("");
            }
            return;
        }

        double padding = std::max({(maxVal - minVal) * 0.08, std::abs(maxVal) * 0.002, 1e-4});
        minVal -= padding;
        maxVal = std::min(maxVal + padding, ceiling);
        if (maxVal <= minVal)
        {
            minVal = maxVal - padding;
        }
        double range = maxVal - minVal;
        if (range <= 0.0)
        {
            range = 1.0;
        }

        std::vector<ChartSeries> chartSeries;
        chartSeries.reserve(GridLines + series.size());
        auto gridColor = LeaderboardStyle::WithAlpha(LeaderboardStyle::Muted, 0.22f);
        for (int i = 0; i < GridLines; ++i)
        {
            float y = static_cast<float>(i) / static_cast<float>(GridLines - 1);
            chartSeries.push_back({{y, y}, gridColor, false, 0.14f, true});
        }

        for (size_t i = 0; i < series.size(); ++i)
        {
            ChartSeries cs;
            cs.color = series[i].color;
            cs.filled = series[i].filled;
            cs.width = 0.32f;
            cs.grid = false;
            cs.values.reserve(sampled[i].size());
            for (double v : sampled[i])
            {
                cs.values.push_back(static_cast<float>((v - minVal) / range));
            }
            chartSeries.push_back(std::move(cs));
        }

        _graphic->SetSeries(std::move(chartSeries));
        for (int i = 0; i < GridLines; ++i)
        {
            if (_valueLabels[i])
            {
                double val = minVal + range * static_cast<double>(i) / static_cast<double>(GridLines - 1);
                _valueLabels[i]->set_text(StringW(format(val)));
            }
        }
    }

    std::vector<double> ScoreChartView::Sample(const std::vector<double>& values)
    {
        if (values.size() <= MaxPoints)
        {
            return values;
        }
        std::vector<double> out;
        out.reserve(MaxPoints);
        for (size_t i = 0; i < MaxPoints; ++i)
        {
            size_t idx = (i * (values.size() - 1)) / (MaxPoints - 1);
            out.push_back(values[idx]);
        }
        return out;
    }
}
