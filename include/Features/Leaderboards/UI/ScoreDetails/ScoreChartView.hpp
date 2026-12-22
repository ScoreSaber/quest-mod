#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/ScoreDetails/LineChartGraphic.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <UnityEngine/RectTransform.hpp>

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    class ScoreChartView
    {
      public:
        ScoreChartView(UnityEngine::RectTransform* stack, Core::Presentation::UIAnimator* animator);

        bool ShowingHands() const { return _showingHands; }
        void Set(const Core::Api::Generated::ScoreStatsResponse& stats);
        void ShowHands(bool hands);

      private:
        struct InputSeries
        {
            const std::vector<double>* values = nullptr;
            UnityEngine::Color color;
            bool filled = false;
        };

        void Render();
        void Plot(const std::function<std::string(double)>& format, double ceiling, const std::vector<InputSeries>& series);
        static std::vector<double> Sample(const std::vector<double>& values);

        SafePtrUnity<LineChartGraphic> _graphic;
        std::array<SafePtrUnity<HMUI::CurvedTextMeshPro>, 3> _valueLabels;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _startLabel;
        SafePtrUnity<HMUI::CurvedTextMeshPro> _endLabel;
        SafePtr<Core::Presentation::UIAnimator> _animator;
        std::optional<Core::Api::Generated::ScoreStatsResponse> _stats;
        bool _showingHands = false;
    };
}
