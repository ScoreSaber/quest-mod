#include "Features/Leaderboards/UI/LeaderboardDeviceIconService.hpp"

#include "Core/Presentation/ScoreSaberAssets.hpp"

#include <HMUI/HoverHint.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Vector2.hpp>

#include <array>
#include <cctype>
#include <string>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::UI, LeaderboardDeviceIconService);

namespace ScoreSaber::Features::Leaderboards::UI
{
    namespace
    {
        struct HeadsetRule
        {
            std::string_view match;
            std::string_view icon;
        };

        struct ControllerRule
        {
            std::string_view match;
            std::string_view left;
            std::string_view right;
        };

        bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle)
        {
            if (needle.empty() || haystack.size() < needle.size())
            {
                return false;
            }
            for (size_t i = 0; i <= haystack.size() - needle.size(); ++i)
            {
                bool match = true;
                for (size_t j = 0; j < needle.size(); ++j)
                {
                    if (std::tolower(static_cast<unsigned char>(haystack[i + j])) != std::tolower(static_cast<unsigned char>(needle[j])))
                    {
                        match = false;
                        break;
                    }
                }
                if (match) return true;
            }
            return false;
        }

        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }

        constexpr std::array<std::string_view, 12> WindowsMixedRealityNames = {
            "Windows MR", "WMR", "Acer", "ASUS", "Dell", "Fujitsu", "HP", "Huawei", "Lenovo", "Medion", "Odyssey", "Samsung"
        };

        constexpr std::array<HeadsetRule, 22> HeadsetRules = {{
            {"Rift CV1", "headset_oculus_rift_cv1"},
            {"Rift DK1", "headset_oculus_dk1"},
            {"Rift DK2", "headset_oculus_dk2"},
            {"Rift S", "headset_oculus_rift_rifts"},
            {"Quest", "headset_oculus_rift_quest"},
            {"Valve Index", "headset_valve_index"},
            {"Steam Frame", "headset_steam_frame"},
            {"Vive Cosmos", "headset_vive_cosmos"},
            {"Vive XR Elite", "headset_vive_cosmos"},
            {"Vive Focus", "headset_vive_focus_vision"},
            {"Vive Pro", "headset_htc_vive_pro"},
            {"Vive", "headset_htc_vive"},
            {"Varjo VR-3", "headset_varjo_vr3"},
            {"Varjo XR-3", "headset_varjo_xr3"},
            {"Varjo XR-4", "headset_varjo_xr4"},
            {"Varjo", "headset_varjo_aero"},
            {"PICO 4", "headset_pico_4"},
            {"Pico", "headset_pico_neo_3"},
            {"Pimax", "headset_pimax"},
            {"DPVR", "headset_dpvr_e4"},
            {"PSVR2", "headset_psvr2"},
            {"Bigscreen", "headset_bigscreen_beyond"}
        }};

        constexpr std::array<ControllerRule, 22> ControllerRules = {{
            {"Quest 1 Touch", "controller_oculus_rift_s_left", "controller_oculus_rift_s_right"},
            {"Quest 2 Touch", "controller_oculus_touch_2_left", "controller_oculus_touch_2_right"},
            {"Quest", "controller_oculus_touch_3_left", "controller_oculus_touch_3_right"},
            {"Rift S", "controller_oculus_rift_s_left", "controller_oculus_rift_s_right"},
            {"Rift", "controller_oculus_touch_cv1_left", "controller_oculus_touch_cv1_right"},
            {"Oculus Remote", "controller_oculus_touch_cv1_left", "controller_oculus_touch_cv1_left"},
            {"Touch", "controller_oculus_touch_3_left", "controller_oculus_touch_3_right"},
            {"Index", "controller_valve_index_knuckles_left", "controller_valve_index_knuckles_right"},
            {"Knuckles", "controller_valve_index_knuckles_left", "controller_valve_index_knuckles_right"},
            {"Steam Frame", "controller_steam_frame_left", "controller_steam_frame_right"},
            {"Vive Cosmos", "controller_vive_cosmos_left", "controller_vive_cosmos_right"},
            {"Tundra Tracker", "tracker_tundra_tracker", "tracker_tundra_tracker"},
            {"Tracker", "tracker_vive_tracker", "tracker_vive_tracker"},
            {"Vive", "controller_htc_vive_wand", "controller_htc_vive_wand"},
            {"Varjo", "controller_varjo_left", "controller_varjo_right"},
            {"Pico", "controller_pico_neo_3_left", "controller_pico_neo_3_right"},
            {"Pimax", "controller_pimax", "controller_pimax"},
            {"E4 Controller", "controller_dpvr_e4_left", "controller_dpvr_e4_right"},
            {"PSVR2", "controller_psvr2_sense_left", "controller_psvr2_sense_right"},
            {"ContactGlove", "controller_contactglove_2_left", "controller_contactglove_2_right"},
            {"etee", "controller_etee_left", "controller_etee_right"},
            {"NOLO", "controller_nolo", "controller_nolo"}
        }};

        constexpr std::array<ControllerRule, 5> TouchRulesByHeadset = {{
            {"Rift CV1", "controller_oculus_touch_cv1_left", "controller_oculus_touch_cv1_right"},
            {"Rift DK2", "controller_oculus_touch_cv1_left", "controller_oculus_touch_cv1_right"},
            {"Rift S", "controller_oculus_rift_s_left", "controller_oculus_rift_s_right"},
            {"Quest 1", "controller_oculus_rift_s_left", "controller_oculus_rift_s_right"},
            {"Quest 2", "controller_oculus_touch_2_left", "controller_oculus_touch_2_right"}
        }};

        std::string_view ResolveHeadsetIcon(std::string_view headset)
        {
            if (headset.empty())
            {
                return {};
            }
            for (const auto& rule : HeadsetRules)
            {
                if (ContainsIgnoreCase(headset, rule.match))
                {
                    return rule.icon;
                }
            }
            for (auto wmr : WindowsMixedRealityNames)
            {
                if (ContainsIgnoreCase(headset, wmr))
                {
                    return "headset_windows_mr";
                }
            }
            return "headset_generic";
        }

        std::string_view ResolveControllerName(std::string_view controller, std::string_view headset)
        {
            if (controller.empty())
            {
                return {};
            }
            if (ContainsIgnoreCase(headset, "PSVR2"))
            {
                return "PSVR2 Sense";
            }
            if (ContainsIgnoreCase(headset, "Steam Frame"))
            {
                return "Steam Frame";
            }
            return controller;
        }

        ControllerRule ResolveControllerRule(std::string_view controller, std::string_view headset)
        {
            if (controller.empty())
            {
                return {};
            }
            if (EqualsIgnoreCase(controller, "Touch"))
            {
                for (const auto& rule : TouchRulesByHeadset)
                {
                    if (ContainsIgnoreCase(headset, rule.match))
                    {
                        return rule;
                    }
                }
            }
            for (const auto& rule : ControllerRules)
            {
                if (ContainsIgnoreCase(controller, rule.match))
                {
                    return rule;
                }
            }
            for (auto wmr : WindowsMixedRealityNames)
            {
                if (ContainsIgnoreCase(controller, wmr))
                {
                    return {wmr, "controller_windows_mr_left", "controller_windows_mr_right"};
                }
            }
            return {};
        }

        std::string_view LegacyHeadsetName(int id)
        {
            switch (id)
            {
                case 1: return "Oculus Rift CV1";
                case 2: return "HTC VIVE";
                case 4: return "HTC VIVE Pro";
                case 8: return "Windows Mixed Reality";
                case 16: return "Oculus Rift S";
                case 32: return "Oculus Quest";
                case 64: return "Valve Index";
                case 128: return "HTC VIVE Cosmos";
                default: return {};
            }
        }

        void AddWidth(HMUI::ImageView* image, float& width, int& count)
        {
            if (image && image->get_gameObject()->get_activeSelf())
            {
                width += image->get_rectTransform()->get_sizeDelta().x;
                ++count;
            }
        }

        void Place(HMUI::ImageView* image, float& x, float y, float spacing)
        {
            if (!image || !image->get_gameObject()->get_activeSelf())
            {
                return;
            }
            float width = image->get_rectTransform()->get_sizeDelta().x;
            image->get_rectTransform()->set_anchoredPosition({x + width * 0.5f, y});
            x += width + spacing;
        }
    }

    void LeaderboardDeviceIconService::ctor()
    {
        INVOKE_CTOR();
    }

    void LeaderboardDeviceIconService::ShowDevices(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, const Data::Score& score, bool visible)
    {
        std::optional<std::string> headset;
        if (visible)
        {
            if (score.deviceHmd.has_value() && !score.deviceHmd->empty())
            {
                headset = score.deviceHmd;
            }
            else if (score.hmd != 0)
            {
                std::string_view friendly = LegacyHeadsetName(score.hmd);
                if (!friendly.empty())
                {
                    headset = std::string(friendly);
                }
            }
        }

        ShowHeadset(headsetImage, headset);
        ShowController(leftControllerImage, visible ? score.deviceControllerLeft : std::nullopt, headset, true);
        ShowController(rightControllerImage, visible ? score.deviceControllerRight : std::nullopt, headset, false);
    }

    void LeaderboardDeviceIconService::ShowHeadset(HMUI::ImageView* image, const std::optional<std::string>& headset)
    {
        std::string_view name = headset.has_value() ? std::string_view(*headset) : std::string_view{};
        Show(image, ResolveHeadsetIcon(name), name);
    }

    void LeaderboardDeviceIconService::ShowController(HMUI::ImageView* image, const std::optional<std::string>& controller, const std::optional<std::string>& headset, bool left)
    {
        std::string_view ctrlName = controller.has_value() ? std::string_view(*controller) : std::string_view{};
        std::string_view hmdName = headset.has_value() ? std::string_view(*headset) : std::string_view{};
        std::string_view resolved = ResolveControllerName(ctrlName, hmdName);
        auto rule = ResolveControllerRule(resolved, hmdName);
        Show(image, left ? rule.left : rule.right, resolved);
    }

    float LeaderboardDeviceIconService::MeasureRow(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, float spacing)
    {
        float width = 0.0f;
        int count = 0;
        AddWidth(headsetImage, width, count);
        AddWidth(leftControllerImage, width, count);
        AddWidth(rightControllerImage, width, count);
        return count > 0 ? width + spacing * static_cast<float>(count - 1) : 0.0f;
    }

    void LeaderboardDeviceIconService::LayOutRow(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, float leftX, float y, float spacing)
    {
        float x = leftX;
        Place(headsetImage, x, y, spacing);
        Place(leftControllerImage, x, y, spacing);
        Place(rightControllerImage, x, y, spacing);
    }

    void LeaderboardDeviceIconService::Show(HMUI::ImageView* image, std::string_view icon, std::string_view name)
    {
        if (!image)
        {
            return;
        }
        bool visible = !icon.empty();
        if (visible)
        {
            std::string resource = "ScoreSaber.Resources.devices.";
            resource.append(icon);
            resource += ".png";
            image->set_sprite(Core::Presentation::ScoreSaberAssets::LoadSprite(resource));
        }
        else
        {
            image->set_sprite(nullptr);
        }
        image->get_gameObject()->SetActive(visible);
        if (auto* hint = image->GetComponent<HMUI::HoverHint*>())
        {
            hint->set_text(StringW(name));
        }
    }
}
