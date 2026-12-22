#include "Features/Leaderboards/UI/RecycledRowTableSource.hpp"

#include "Features/Leaderboards/UI/UIElements.hpp"

#include <System/Collections/Generic/List_1.hpp>
#include <UnityEngine/GameObject.hpp>

#include <algorithm>
#include <vector>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, RecycledRowCell);
DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, RecycledRowTableSource);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace RecycledRowChrome
    {
        UnityEngine::RectTransform* InitializeContent(UnityEngine::GameObject* gameObject)
        {
            auto* root = gameObject->GetComponent<UnityEngine::RectTransform*>();
            UIElements::Stretch(root);
            return UIElements::CreateFreeRect(root, "Content");
        }

        HMUI::ImageView* InitializeHoverBackground(UnityEngine::RectTransform* content, Core::Presentation::ScoreSaberUIMaterials* materials, float insetX)
        {
            auto* background = UIElements::CreateImage(content, "Background", {0.0f, 0.0f}, {0.0f, 0.0f});
            if (materials)
            {
                materials->ConfigureRoundedRect(background);
            }
            UIElements::Skew(background);
            UIElements::Stretch(background->get_rectTransform(), insetX, 0.4f);
            background->set_color(UnityEngine::Color::get_clear());
            background->set_raycastTarget(true);
            return background;
        }

        void ResetBackground(HMUI::ImageView* background, Core::Presentation::UIAnimator* animator, UnityEngine::Color color)
        {
            if (background)
            {
                if (animator)
                {
                    animator->Kill(background, "color");
                }
                background->set_color(color);
            }
        }

        void ClearChrome(UnityEngine::RectTransform* content, HMUI::ImageView* background, Core::Presentation::UIAnimator* animator)
        {
            if (background && animator)
            {
                animator->Kill(background, "color");
            }
            if (content && animator)
            {
                animator->ResetAppear(content);
            }
        }
    }

    void RecycledRowCell::ctor()
    {
        INVOKE_CTOR();
    }

    void RecycledRowCell::WasPreparedForReuse()
    {
        if (OnClear)
        {
            OnClear();
        }
    }

    void RecycledRowTableSource::ctor()
    {
        INVOKE_CTOR();
    }

    RecycledRowTableSource* RecycledRowTableSource::Create(
        std::string reuseIdentifier,
        float rowHeight,
        std::function<int32_t()> countFn,
        std::function<RecycledRowHandle(UnityEngine::GameObject*)> createRowFn,
        std::function<void(UnityEngine::MonoBehaviour*, int32_t)> bindRowFn)
    {
        auto* source = RecycledRowTableSource::New_ctor();
        source->_reuseIdentifier = std::move(reuseIdentifier);
        source->_rowHeight = rowHeight;
        source->_countFn = std::move(countFn);
        source->_createRowFn = std::move(createRowFn);
        source->_bindRowFn = std::move(bindRowFn);
        return source;
    }

    float RecycledRowTableSource::CellSize(int32_t)
    {
        return _rowHeight;
    }

    int32_t RecycledRowTableSource::NumberOfCells()
    {
        return _countFn ? _countFn() : 0;
    }

    UnityW<HMUI::TableCell> RecycledRowTableSource::CellForIdx(HMUI::TableView* tableView, int32_t idx)
    {
        StringW reuseId(_reuseIdentifier);
        RecycledRowCell* cell = nullptr;
        if (auto dequeued = tableView->DequeueReusableCellForIdentifier(reuseId))
        {
            cell = il2cpp_utils::try_cast<RecycledRowCell>(dequeued.ptr()).value_or(nullptr);
        }

        if (!cell)
        {
            auto* go = UnityEngine::GameObject::New_ctor(reuseId);
            go->set_layer(5);
            go->AddComponent<UnityEngine::RectTransform*>();
            cell = go->AddComponent<RecycledRowCell*>();
            cell->set_reuseIdentifier(reuseId);
            cell->set_interactable(false);
            cell->get_transform()->SetParent(tableView->get_contentTransform(), false);
            if (_createRowFn)
            {
                auto handle = _createRowFn(go);
                cell->Row = handle.row;
                cell->Content = handle.content;
                cell->OnClear = std::move(handle.onClear);
            }
        }

        if (cell->Row && _bindRowFn)
        {
            _bindRowFn(cell->Row, idx);
        }
        return cell;
    }

    namespace TableReveal
    {
        int Reveal(HMUI::TableView* table, Core::Presentation::UIAnimator* animator, UnityEngine::Vector2 offset)
        {
            if (!table || !animator)
            {
                return 0;
            }

            std::vector<std::pair<int32_t, UnityEngine::RectTransform*>> rows;
            if (auto* visible = table->_visibleCells)
            {
                int32_t count = visible->get_Count();
                for (int32_t i = 0; i < count; ++i)
                {
                    auto current = visible->get_Item(i);
                    if (auto cell = il2cpp_utils::try_cast<RecycledRowCell>(current.ptr()).value_or(nullptr))
                    {
                        if (cell->Content)
                        {
                            rows.emplace_back(cell->get_idx(), cell->Content);
                        }
                    }
                }
            }

            std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            for (size_t i = 0; i < rows.size(); ++i)
            {
                animator->Appear(rows[i].second, offset, Core::Presentation::UIAnimator::Standard, static_cast<float>(i) * Core::Presentation::UIAnimator::Step);
            }
            return static_cast<int>(rows.size());
        }
    }
}
