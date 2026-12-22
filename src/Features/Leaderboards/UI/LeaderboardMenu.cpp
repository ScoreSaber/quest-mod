#include "Utils/SafePtr.hpp"
#include "Features/Leaderboards/UI/LeaderboardMenu.hpp"

#include "Features/Leaderboards/UI/UIElements.hpp"
#include "assets.hpp"

#include <HMUI/ViewController.hpp>
#include <UnityEngine/UI/Graphic.hpp>
#include <UnityEngine/Vector2.hpp>
#include <UnityEngine/Vector3.hpp>
#include <bsml/shared/BSML.hpp>

#include <vector>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, LeaderboardMenu);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        constexpr float ItemHeight = 5.6f;
        constexpr float ItemSpacing = 0.8f;
        constexpr float Padding = 2.0f;
        constexpr float ButtonOverlap = 4.0f;
        constexpr float DepthBiasZ = -0.1f;
        constexpr int SortingOrder = 10;
    }

    void LeaderboardMenu::ctor(Core::Presentation::UIAnimator* animator)
    {
        INVOKE_CTOR();
        _animator = animator;
    }

    void LeaderboardMenu::DisableChildRaycasts(BSML::ClickableImage* row)
    {
        if (!row) return;
        auto graphics = row->GetComponentsInChildren<UnityEngine::UI::Graphic*>(true);
        for (auto g : graphics)
        {
            if (g && g->get_transform().ptr() != row->get_transform().ptr())
            {
                g->set_raycastTarget(false);
            }
        }
    }

    void LeaderboardMenu::Show(UnityEngine::RectTransform* button, bool competeVisible, bool profileVisible)
    {
        if (!button) return;
        auto* vc = button->GetComponentInParent<HMUI::ViewController*>();
        auto parent = vc ? vc->get_transform() : button->get_parent();
        if (!_modal && parent)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::LeaderboardMenu_bsml, parent, this);
            DisableChildRaycasts(_profileRow);
            DisableChildRaycasts(_rankingsRow);
            DisableChildRaycasts(_competeRow);
            DisableChildRaycasts(_settingsRow);
            DisableChildRaycasts(_aboutRow);
        }
        if (!_modal) return;

        if (_profileRow) _profileRow->get_gameObject()->SetActive(profileVisible);
        if (_competeRow) _competeRow->get_gameObject()->SetActive(competeVisible);

        std::vector<UnityEngine::Component*> visible;
        if (_profileRow && profileVisible) visible.push_back(_profileRow);
        if (_rankingsRow) visible.push_back(_rankingsRow);
        if (_competeRow && competeVisible) visible.push_back(_competeRow);
        if (_settingsRow) visible.push_back(_settingsRow);
        if (_aboutRow) visible.push_back(_aboutRow);

        int count = static_cast<int>(visible.size());
        auto* rect = _modal->GetComponent<UnityEngine::RectTransform*>();
        if (rect && count > 0)
        {
            float width = rect->get_sizeDelta().x;
            rect->set_sizeDelta({width, Padding * 2.0f + count * ItemHeight + (count - 1) * ItemSpacing});
        }

        SafePtrUnity<UnityEngine::RectTransform> safeButton(button);
        SafePtrUnity<UnityEngine::RectTransform> safeRect(rect);
        UIElements::ShowModal(_modal, true, false, SortingOrder, [safeButton, safeRect]() {
            if (!safeButton || !safeRect) return;
            auto corners = ArrayW<UnityEngine::Vector3>(4);
            safeButton->GetWorldCorners(corners);
            auto parentT = safeRect->get_parent();
            if (!parentT) return;
            auto bottomRight = parentT->InverseTransformPoint(corners[3]);
            safeRect->set_pivot({1.0f, 1.0f});
            safeRect->set_localPosition({bottomRight.x, bottomRight.y + ButtonOverlap, DepthBiasZ});
        });

        if (_animator)
        {
            _animator->SettleAll(visible, 0.04f, 0.035f);
        }
    }

    void LeaderboardMenu::Hide(bool animated)
    {
        if (animated)
        {
            if (_modal) _modal->Hide(true, nullptr);
        }
        else
        {
            UIElements::HideModalImmediate(_modal);
        }
    }

    void LeaderboardMenu::ClickedProfile() { Hide(false); ProfileSelected.Invoke(); }
    void LeaderboardMenu::ClickedRankings() { Hide(false); RankingsSelected.Invoke(); }
    void LeaderboardMenu::ClickedCompete() { Hide(false); CompeteSelected.Invoke(); }
    void LeaderboardMenu::ClickedSettings() { Hide(false); SettingsSelected.Invoke(); }
    void LeaderboardMenu::ClickedAbout() { Hide(false); AboutSelected.Invoke(); }
}
