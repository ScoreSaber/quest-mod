#pragma once
#include <System/Object.hpp>

#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Core/Presentation/UIAnimator.hpp"

#include <HMUI/ImageView.hpp>
#include <HMUI/TableCell.hpp>
#include <HMUI/TableView.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Vector2.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <string>

namespace ScoreSaber::Features::Leaderboards::UI
{
    struct RecycledRowHandle
    {
        UnityEngine::MonoBehaviour* row = nullptr;
        UnityEngine::RectTransform* content = nullptr;
        std::function<void()> onClear;
    };

    namespace RecycledRowChrome
    {
        UnityEngine::RectTransform* InitializeContent(UnityEngine::GameObject* gameObject);
        HMUI::ImageView* InitializeHoverBackground(UnityEngine::RectTransform* content, Core::Presentation::ScoreSaberUIMaterials* materials, float insetX = 1.1f);
        void ResetBackground(HMUI::ImageView* background, Core::Presentation::UIAnimator* animator, UnityEngine::Color color);
        void ClearChrome(UnityEngine::RectTransform* content, HMUI::ImageView* background, Core::Presentation::UIAnimator* animator);
    }
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, RecycledRowCell, HMUI::TableCell) {
    DECLARE_INSTANCE_FIELD(UnityEngine::MonoBehaviour*, Row);
    DECLARE_INSTANCE_FIELD(UnityEngine::RectTransform*, Content);
    DECLARE_OVERRIDE_METHOD_MATCH(void, WasPreparedForReuse, &HMUI::TableCell::WasPreparedForReuse);
    DECLARE_DEFAULT_CTOR();

  public:
    std::function<void()> OnClear;
};

DECLARE_CLASS_CODEGEN_INTERFACES(
    ScoreSaber::Features::Leaderboards::UI,
    RecycledRowTableSource,
    System::Object,
    HMUI::TableView::IDataSource*) {
    DECLARE_OVERRIDE_METHOD_MATCH(float, CellSize, &HMUI::TableView::IDataSource::CellSize, int32_t idx);
    DECLARE_OVERRIDE_METHOD_MATCH(int32_t, NumberOfCells, &HMUI::TableView::IDataSource::NumberOfCells);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityW<HMUI::TableCell>, CellForIdx, &HMUI::TableView::IDataSource::CellForIdx, HMUI::TableView* tableView, int32_t idx);
    DECLARE_CTOR(ctor);

  public:
    static RecycledRowTableSource* Create(
        std::string reuseIdentifier,
        float rowHeight,
        std::function<int32_t()> countFn,
        std::function<RecycledRowHandle(UnityEngine::GameObject*)> createRowFn,
        std::function<void(UnityEngine::MonoBehaviour*, int32_t)> bindRowFn);

  private:
    std::string _reuseIdentifier;
    float _rowHeight = 6.6f;
    std::function<int32_t()> _countFn;
    std::function<RecycledRowHandle(UnityEngine::GameObject*)> _createRowFn;
    std::function<void(UnityEngine::MonoBehaviour*, int32_t)> _bindRowFn;
};

namespace ScoreSaber::Features::Leaderboards::UI::TableReveal
{
    int Reveal(HMUI::TableView* table, Core::Presentation::UIAnimator* animator, UnityEngine::Vector2 offset);
}
