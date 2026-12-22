#pragma once
#include "Utils/SafePtr.hpp"

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ImageView.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Sprite.hpp>

#include <array>
#include <memory>
#include <vector>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails
{
    class HandAccuracyView;

    class ScoreStatsView
    {
      public:
        ScoreStatsView(UnityEngine::RectTransform* hands, UnityEngine::RectTransform* chips, UnityEngine::Sprite* ring,
                       Core::Presentation::ScoreSaberUIMaterials* materials, Core::Presentation::UIAnimator* animator);
        ~ScoreStatsView();

        float Set(const Core::Api::Generated::ScoreStatsResponse& stats, bool fullCombo);

      private:
        void SetGrid(const std::vector<Core::Api::Generated::ScoreStatsResponseGridCutDetailsGridItem>& grid);
        float SetChips(const Core::Api::Generated::ScoreStatsResponse& stats, bool fullCombo);
        float LayOutChips(size_t count);

        std::unique_ptr<HandAccuracyView> _left;
        std::unique_ptr<HandAccuracyView> _right;
        std::array<std::pair<SafePtrUnity<HMUI::ImageView>, SafePtrUnity<HMUI::CurvedTextMeshPro>>, 12> _cells;
        SafePtrUnity<UnityEngine::RectTransform> _chipArea;
        std::vector<std::unique_ptr<StatChip>> _chips;
        SafePtr<Core::Presentation::UIAnimator> _animator;
    };
}
