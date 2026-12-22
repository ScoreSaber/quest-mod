#pragma once
#include "Utils/SafePtr.hpp"

#include <HMUI/CurvedCanvasSettingsHelper.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/UI/MaskableGraphic.hpp>
#include <UnityEngine/UI/VertexHelper.hpp>
#include <custom-types/shared/macros.hpp>

#include <vector>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    struct ChartSeries
    {
        std::vector<float> values;
        UnityEngine::Color color = {1.0f, 1.0f, 1.0f, 1.0f};
        bool filled = false;
        float width = 0.32f;
        bool grid = false;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI::ScoreDetails, LineChartGraphic, UnityEngine::UI::MaskableGraphic) {
    DECLARE_OVERRIDE_METHOD_MATCH(void, Awake, &UnityEngine::UI::MaskableGraphic::Awake);
    DECLARE_OVERRIDE_METHOD_MATCH(void, OnPopulateMesh, static_cast<void (UnityEngine::UI::Graphic::*)(UnityEngine::UI::VertexHelper*)>(&UnityEngine::UI::Graphic::OnPopulateMesh), UnityEngine::UI::VertexHelper* vertexHelper);
    DECLARE_CTOR(ctor);

  public:
    void SetReveal(float value);
    void SetSeries(std::vector<ChartSeries> series);

  private:
    SafePtr<HMUI::CurvedCanvasSettingsHelper> _curvedCanvasSettingsHelper;
    std::vector<ChartSeries> _series;
    float _reveal = 1.0f;
};
