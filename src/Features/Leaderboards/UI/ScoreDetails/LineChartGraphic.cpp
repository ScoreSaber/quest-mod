#include "Features/Leaderboards/UI/ScoreDetails/LineChartGraphic.hpp"

#include <HMUI/CurvedCanvasSettings.hpp>
#include <UnityEngine/Color32.hpp>
#include <UnityEngine/Rect.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/UIVertex.hpp>
#include <UnityEngine/Vector2.hpp>
#include <UnityEngine/Vector3.hpp>
#include <UnityEngine/Vector4.hpp>
#include <bsml/shared/Helpers/getters.hpp>

#include <algorithm>
#include <cmath>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI::ScoreDetails, LineChartGraphic);

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    namespace
    {
        constexpr float MaxPieceWidth = 1.0f;
        constexpr float FillAlpha = 0.16f;

        UnityEngine::Color32 ToColor32(UnityEngine::Color c)
        {
            UnityEngine::Color32 out {};
            out.r = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(c.r * 255.0f)), 0, 255));
            out.g = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(c.g * 255.0f)), 0, 255));
            out.b = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(c.b * 255.0f)), 0, 255));
            out.a = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(c.a * 255.0f)), 0, 255));
            return out;
        }

        void AddVertex(UnityEngine::UI::VertexHelper* vh, UnityEngine::Vector2 pos, UnityEngine::Color color, UnityEngine::Vector2 radius)
        {
            UnityEngine::UIVertex v {};
            v.position = {pos.x, pos.y, 0.0f};
            v.color = ToColor32(color);
            v.uv0 = {0.0f, 0.0f, 0.0f, 0.0f};
            v.uv1 = {0.0f, 0.0f, 0.0f, 0.0f};
            v.uv2 = {radius.x, radius.y, 0.0f, 0.0f};
            v.uv3 = {0.0f, 0.0f, 0.0f, 0.0f};
            v.normal = {0.0f, 0.0f, 0.0f};
            v.tangent = {0.0f, 0.0f, 0.0f, 0.0f};
            vh->AddVert(v);
        }

        void AddQuad(UnityEngine::UI::VertexHelper* vh, UnityEngine::Vector2 a, UnityEngine::Vector2 b, UnityEngine::Vector2 c, UnityEngine::Vector2 d,
                     UnityEngine::Color lower, UnityEngine::Color upper, UnityEngine::Vector2 radius)
        {
            int32_t index = vh->get_currentVertCount();
            AddVertex(vh, a, lower, radius);
            AddVertex(vh, b, upper, radius);
            AddVertex(vh, c, upper, radius);
            AddVertex(vh, d, lower, radius);
            vh->AddTriangle(index, index + 1, index + 2);
            vh->AddTriangle(index + 2, index + 3, index);
        }

        void AddLine(UnityEngine::UI::VertexHelper* vh, UnityEngine::Vector2 start, UnityEngine::Vector2 end, float width, UnityEngine::Color color, UnityEngine::Vector2 radius)
        {
            float dx = end.x - start.x;
            float dy = end.y - start.y;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len <= 1e-6f)
            {
                return;
            }
            UnityEngine::Vector2 dir {dx / len, dy / len};
            UnityEngine::Vector2 normal {-dir.y * (width * 0.5f), dir.x * (width * 0.5f)};
            UnityEngine::Vector2 extend {dir.x * (width * 0.25f), dir.y * (width * 0.25f)};
            AddQuad(vh,
                    {start.x - extend.x - normal.x, start.y - extend.y - normal.y},
                    {start.x - extend.x + normal.x, start.y - extend.y + normal.y},
                    {end.x + extend.x + normal.x, end.y + extend.y + normal.y},
                    {end.x + extend.x - normal.x, end.y + extend.y - normal.y},
                    color, color, radius);
        }

        void AddFill(UnityEngine::UI::VertexHelper* vh, UnityEngine::Vector2 start, UnityEngine::Vector2 end, float bottom, UnityEngine::Color color, UnityEngine::Vector2 radius)
        {
            auto top = color;
            top.a *= FillAlpha;
            auto fade = color;
            fade.a = 0.0f;
            AddQuad(vh, {start.x, bottom}, start, end, {end.x, bottom}, fade, top, radius);
        }

        UnityEngine::Vector2 Lerp2(UnityEngine::Vector2 a, UnityEngine::Vector2 b, float t)
        {
            return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
        }
    }

    void LineChartGraphic::ctor()
    {
        INVOKE_CTOR();
    }

    void LineChartGraphic::Awake()
    {
        _curvedCanvasSettingsHelper = HMUI::CurvedCanvasSettingsHelper::New_ctor();
        set_material(BSML::Helpers::GetUINoGlowMat());
        set_raycastTarget(false);
    }

    void LineChartGraphic::SetReveal(float value)
    {
        float clamped = std::clamp(value, 0.0f, 1.0f);
        if (std::abs(_reveal - clamped) < 1e-5f)
        {
            return;
        }
        _reveal = clamped;
        SetVerticesDirty();
    }

    void LineChartGraphic::SetSeries(std::vector<ChartSeries> series)
    {
        _series = std::move(series);
        SetVerticesDirty();
    }

    void LineChartGraphic::OnPopulateMesh(UnityEngine::UI::VertexHelper* vertexHelper)
    {
        vertexHelper->Clear();
        if (!_curvedCanvasSettingsHelper)
        {
            _curvedCanvasSettingsHelper = HMUI::CurvedCanvasSettingsHelper::New_ctor();
        }
        auto curvedSettings = _curvedCanvasSettingsHelper->GetCurvedCanvasSettings(get_canvas());
        UnityEngine::Vector2 radius {curvedSettings ? curvedSettings->get_radius() : 0.0f, 0.0f};
        auto rect = get_rectTransform()->get_rect();
        float xMin = rect.get_xMin();
        float xMax = rect.get_xMax();
        float yMin = rect.get_yMin();
        float width = rect.get_width();
        float height = rect.get_height();
        float revealX = xMin + width * _reveal;

        for (const auto& series : _series)
        {
            if (series.values.size() < 2)
            {
                continue;
            }
            float limit = series.grid ? xMax : revealX;
            size_t count = series.values.size();
            auto point = [&](size_t idx) -> UnityEngine::Vector2 {
                float raw = series.values[idx];
                float norm = std::isfinite(raw) ? std::clamp(raw, 0.0f, 1.0f) : 0.0f;
                return {
                    xMin + width * static_cast<float>(idx) / static_cast<float>(count - 1),
                    yMin + height * norm
                };
            };

            for (size_t i = 0; i + 1 < count; ++i)
            {
                auto from = point(i);
                auto to = point(i + 1);
                int pieces = std::max(1, static_cast<int>(std::ceil(std::abs(to.x - from.x) / MaxPieceWidth)));
                for (int piece = 0; piece < pieces; ++piece)
                {
                    auto start = Lerp2(from, to, static_cast<float>(piece) / static_cast<float>(pieces));
                    auto end = Lerp2(from, to, static_cast<float>(piece + 1) / static_cast<float>(pieces));
                    if (start.x >= limit)
                    {
                        break;
                    }
                    if (end.x > limit && std::abs(end.x - start.x) > 1e-6f)
                    {
                        end = Lerp2(start, end, (limit - start.x) / (end.x - start.x));
                    }
                    if (series.filled)
                    {
                        AddFill(vertexHelper, start, end, yMin, series.color, radius);
                    }
                    AddLine(vertexHelper, start, end, series.width, series.color, radius);
                }
            }
        }
    }
}
