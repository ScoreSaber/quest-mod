#include "Utils/SafePtr.hpp"
#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"

#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/Realms/RealmSwitcher.hpp"
#include "logging.hpp"

#include <TMPro/FontStyles.hpp>
#include <TMPro/TextAlignmentOptions.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/RectOffset.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/TextAnchor.hpp>
#include <UnityEngine/UI/ContentSizeFitter.hpp>
#include <UnityEngine/UI/GridLayoutGroup.hpp>
#include <UnityEngine/UI/HorizontalLayoutGroup.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <UnityEngine/UI/Outline.hpp>
#include <UnityEngine/UI/VerticalLayoutGroup.hpp>
#include <Zenject/DiContainer.hpp>
#include <bsml/shared/BSML/Macros/BSMLMacro.hpp>
#include <bsml/shared/BSML/Parsing/BSMLNodeParser.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <bsml/shared/BSML/Parsing/BSMLStringValue.hpp>
#include <bsml/shared/BSML/Tags/ClickableImageTag.hpp>
#include <bsml/shared/BSML/Tags/GridLayoutTag.hpp>
#include <bsml/shared/BSML/Tags/HorizontalTag.hpp>
#include <bsml/shared/BSML/Tags/ImageTag.hpp>
#include <bsml/shared/BSML/Tags/TextTag.hpp>
#include <bsml/shared/BSML/Tags/VerticalTag.hpp>
#include <bsml/shared/BSML/TypeHandlers/TypeHandler.hpp>
#include <bsml/shared/Helpers/getters.hpp>
#include <bsml/shared/Helpers/utilities.hpp>
#include <fmt/format.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

DEFINE_TYPE(ScoreSaber::Core::Presentation::BSML, ScoreSaberPaletteHost);
DEFINE_TYPE(ScoreSaber::Core::Presentation::BSML, ScoreSaberGrid);
DEFINE_TYPE(ScoreSaber::Core::Presentation::BSML, ScoreSaberButton);

namespace ScoreSaber::Core::Presentation::BSML
{
    using namespace ScoreSaber::Features::Leaderboards::UI;

    void ScoreSaberPaletteHost::ctor()
    {
        INVOKE_CTOR();
        primary = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Primary));
        primary_hover = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::PrimaryHover));
        foreground = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Foreground));
        muted = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Muted));
        disabled = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Disabled));
        surface = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Surface));
        overlay = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::Overlay));
        avatar_ring = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::WithAlpha(LeaderboardStyle::Primary, 0.55f)));
        skeleton = StringW(LeaderboardStyle::ToHtmlRgba(LeaderboardStyle::WithAlpha(LeaderboardStyle::Foreground, 0.06f)));
        clear = StringW(LeaderboardStyle::ToHtmlRgba(UnityEngine::Color(0.0f, 0.0f, 0.0f, 0.0f)));
    }

    void ScoreSaberGrid::ctor()
    {
        INVOKE_CTOR();
    }

    void ScoreSaberButton::ctor()
    {
        INVOKE_CTOR();
    }

    void ScoreSaberButton::ApplyText(std::string_view text)
    {
        bool active = !text.empty();
        if (Label)
        {
            Label->set_text(StringW(text));
            Label->get_gameObject()->SetActive(active);
        }
        UpdateDefaultAlignment();
    }

    void ScoreSaberButton::ApplyIcon(std::string_view resource)
    {
        bool active = !resource.empty();
        if (Icon)
        {
            Icon->get_gameObject()->SetActive(active);
            if (active)
            {
                ScoreSaberAssets::SetImageResource(Icon, resource);
            }
        }
        UpdateDefaultAlignment();
    }

    void ScoreSaberButton::ResetHighlight()
    {
        if (Background)
        {
            Background->OnPointerExit(nullptr);
        }
    }

    void ScoreSaberButton::OnDisable()
    {
        ResetHighlight();
    }

    void ScoreSaberButton::UpdateDefaultAlignment()
    {
        if (!HasCustomAlignment && Label)
        {
            bool iconActive = Icon && Icon->get_gameObject()->get_activeSelf();
            Label->set_alignment(iconActive ? TMPro::TextAlignmentOptions::CaplineLeft : TMPro::TextAlignmentOptions::Capline);
        }
    }

    namespace
    {
        ScoreSaberUIMaterials* ResolveMaterials()
        {
            auto* container = ::BSML::Helpers::GetDiContainer();
            if (container)
            {
                auto* resolved = container->TryResolve<ScoreSaberUIMaterials*>();
                if (resolved)
                {
                    return resolved;
                }
            }
            static SafePtr<ScoreSaberUIMaterials> fallback;
            if (!fallback)
            {
                fallback = ScoreSaberUIMaterials::New_ctor();
            }
            return fallback.ptr();
        }

        std::string XmlEscape(std::string_view value)
        {
            std::string out;
            out.reserve(value.size());
            for (char c : value)
            {
                switch (c)
                {
                    case '&': out += "&amp;"; break;
                    case '<': out += "&lt;"; break;
                    case '>': out += "&gt;"; break;
                    case '\'': out += "&apos;"; break;
                    case '"': out += "&quot;"; break;
                    default: out.push_back(c); break;
                }
            }
            return out;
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

        TMPro::TextAlignmentOptions ParseTextAlignment(std::string_view value)
        {
            if (value == "TopLeft") return TMPro::TextAlignmentOptions::TopLeft;
            if (value == "Top") return TMPro::TextAlignmentOptions::Top;
            if (value == "TopRight") return TMPro::TextAlignmentOptions::TopRight;
            if (value == "Left") return TMPro::TextAlignmentOptions::Left;
            if (value == "Center") return TMPro::TextAlignmentOptions::Center;
            if (value == "Right") return TMPro::TextAlignmentOptions::Right;
            if (value == "BottomLeft") return TMPro::TextAlignmentOptions::BottomLeft;
            if (value == "Bottom") return TMPro::TextAlignmentOptions::Bottom;
            if (value == "BottomRight") return TMPro::TextAlignmentOptions::BottomRight;
            if (value == "CaplineLeft") return TMPro::TextAlignmentOptions::CaplineLeft;
            if (value == "Capline") return TMPro::TextAlignmentOptions::Capline;
            if (value == "CaplineRight") return TMPro::TextAlignmentOptions::CaplineRight;
            if (value == "MidlineLeft") return TMPro::TextAlignmentOptions::MidlineLeft;
            if (value == "Midline") return TMPro::TextAlignmentOptions::Midline;
            if (value == "MidlineRight") return TMPro::TextAlignmentOptions::MidlineRight;
            if (value == "BaselineLeft") return TMPro::TextAlignmentOptions::BaselineLeft;
            if (value == "Baseline") return TMPro::TextAlignmentOptions::Baseline;
            if (value == "BaselineRight") return TMPro::TextAlignmentOptions::BaselineRight;
            return TMPro::TextAlignmentOptions::Capline;
        }

        class RowTag final : public ::BSML::HorizontalTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                auto* go = ::BSML::HorizontalTag::CreateObject(parent);
                if (auto* layout = go->GetComponent<UnityEngine::UI::HorizontalLayoutGroup*>())
                {
                    layout->set_childForceExpandWidth(false);
                    layout->set_childForceExpandHeight(false);
                }
                return go;
            }
        };

        class ColumnTag final : public ::BSML::VerticalTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                auto* go = ::BSML::VerticalTag::CreateObject(parent);
                if (auto* layout = go->GetComponent<UnityEngine::UI::VerticalLayoutGroup*>())
                {
                    layout->set_childForceExpandWidth(false);
                    layout->set_childForceExpandHeight(false);
                }
                return go;
            }
        };

        class PillTag final : public ::BSML::HorizontalTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                constexpr float DefaultHeight = 4.4f;
                auto* go = ::BSML::HorizontalTag::CreateObject(parent);
                if (auto* layout = go->GetComponent<UnityEngine::UI::HorizontalLayoutGroup*>())
                {
                    layout->set_childForceExpandWidth(false);
                    layout->set_childForceExpandHeight(false);
                    layout->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
                    layout->set_padding(UnityEngine::RectOffset::New_ctor(2, 2, 0, 0));
                }

                auto* fitter = go->GetComponent<UnityEngine::UI::ContentSizeFitter*>();
                if (!fitter)
                {
                    fitter = go->AddComponent<UnityEngine::UI::ContentSizeFitter*>();
                }
                fitter->set_horizontalFit(UnityEngine::UI::ContentSizeFitter::FitMode::PreferredSize);

                auto* le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
                if (!le)
                {
                    le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
                }
                le->set_preferredHeight(DefaultHeight);

                UIElements::AddPillBackground(go->GetComponent<UnityEngine::RectTransform*>(), DefaultHeight, ResolveMaterials(), LeaderboardStyle::Primary);
                return go;
            }
        };

        class CardTag final : public ::BSML::VerticalTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                constexpr float DefaultRadius = 1.2f;
                auto* go = ::BSML::VerticalTag::CreateObject(parent);
                if (auto* layout = go->GetComponent<UnityEngine::UI::VerticalLayoutGroup*>())
                {
                    layout->set_childForceExpandWidth(false);
                    layout->set_childForceExpandHeight(false);
                }
                UIElements::AddCardBackground(go->GetComponent<UnityEngine::RectTransform*>(), ResolveMaterials(), DefaultRadius);
                return go;
            }
        };

        class SeparatorTag final : public ::BSML::ImageTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                auto* go = ::BSML::ImageTag::CreateObject(parent);
                if (auto* image = go->GetComponent<HMUI::ImageView*>())
                {
                    ScoreSaberAssets::SetImageResource(image, "ScoreSaber.Resources.pixel.png");
                    image->set_color(LeaderboardStyle::Separator);
                    image->set_raycastTarget(false);
                }
                auto* le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
                if (!le)
                {
                    le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
                }
                le->set_preferredHeight(0.18f);
                return go;
            }
        };

        class GridTag final : public ::BSML::GridLayoutTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                auto* go = ::BSML::GridLayoutTag::CreateObject(parent);
                go->AddComponent<ScoreSaberGrid*>();
                return go;
            }
        };

        class ButtonTag final : public ::BSML::ClickableImageTag
        {
          public:
            void HandleChildren(UnityEngine::Transform*, ::BSML::BSMLParserParams&, std::vector<std::unique_ptr<::BSML::ComponentTypeWithData>>&) const override
            {
            }

            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                auto* go = ::BSML::ClickableImageTag::CreateObject(parent);
                auto* background = go->GetComponent<::BSML::ClickableImage*>();
                background->set_defaultColor(LeaderboardStyle::Control);
                background->set_highlightColor(LeaderboardStyle::Primary);
                ResolveMaterials()->ConfigureOutlinedRect(background);

                auto* contentGo = UnityEngine::GameObject::New_ctor("Content");
                contentGo->set_layer(5);
                auto* contentRect = contentGo->AddComponent<UnityEngine::RectTransform*>();
                contentRect->SetParent(go->get_transform(), false);
                UIElements::Stretch(contentRect);

                auto* content = contentGo->AddComponent<UnityEngine::UI::HorizontalLayoutGroup*>();
                content->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
                content->set_childControlWidth(true);
                content->set_childControlHeight(true);
                content->set_childForceExpandWidth(false);
                content->set_childForceExpandHeight(false);
                content->set_spacing(0.8f);

                auto* icon = UIElements::CreateImage(contentRect, "Icon", {0.0f, 0.0f}, {2.2f, 2.2f});
                icon->set_preserveAspect(true);
                icon->set_color(LeaderboardStyle::Foreground);
                icon->set_raycastTarget(false);
                auto* iconLayout = icon->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
                iconLayout->set_preferredWidth(2.2f);
                iconLayout->set_preferredHeight(2.2f);
                icon->get_gameObject()->SetActive(false);

                auto* label = UIElements::CreateText(contentRect, "Label", {0.0f, 0.0f}, {0.0f, 0.0f}, 2.8f, TMPro::TextAlignmentOptions::Capline);
                label->set_fontStyle(TMPro::FontStyles::Bold);
                label->set_color(LeaderboardStyle::Foreground);
                label->get_gameObject()->SetActive(false);

                auto* button = go->AddComponent<ScoreSaberButton*>();
                button->Background = background;
                button->Content = content;
                button->Icon = icon;
                button->IconLayout = iconLayout;
                button->Label = label;
                return go;
            }
        };

        class PaletteMacro final : public ::BSML::BSMLMacro
        {
          public:
            PropMap get_props() const override { return {}; }

            void Execute(UnityEngine::Transform*, const std::map<std::string, std::string>&, ::BSML::BSMLParserParams& parserParams, std::vector<std::unique_ptr<::BSML::ComponentTypeWithData>>&) const override
            {
                static SafePtr<ScoreSaberPaletteHost> paletteHost;
                if (!paletteHost)
                {
                    paletteHost = ScoreSaberPaletteHost::New_ctor();
                }

                auto* klass = i2c::class_of<ScoreSaberPaletteHost*>();
                static constexpr std::array<std::pair<const char*, const char*>, 10> entries = {{
                    {"primary", "primary"},
                    {"primary-hover", "primary_hover"},
                    {"foreground", "foreground"},
                    {"muted", "muted"},
                    {"disabled", "disabled"},
                    {"surface", "surface"},
                    {"overlay", "overlay"},
                    {"avatar-ring", "avatar_ring"},
                    {"skeleton", "skeleton"},
                    {"clear", "clear"}
                }};

                for (const auto& [keyName, fieldName] : entries)
                {
                    std::string key(keyName);
                    if (parserParams.TryGetValue(key))
                    {
                        continue;
                    }
                    auto* field = i2c::functions::class_get_field_from_name(klass, fieldName);
                    if (!field)
                    {
                        continue;
                    }
                    auto* value = new ::BSML::BSMLValue();
                    value->name = key;
                    value->host = reinterpret_cast<System::Object*>(paletteHost.ptr());
                    value->fieldInfo = field;
                    value->setterInfo = nullptr;
                    value->getterInfo = nullptr;
                    parserParams.AddValue(key, value);
                }
            }
        };

        class TemplateMacro : public ::BSML::BSMLMacro
        {
          protected:
            virtual std::string BuildMarkup(const std::map<std::string, std::string>& data) const = 0;

          public:
            void Execute(UnityEngine::Transform* parent, const std::map<std::string, std::string>& data, ::BSML::BSMLParserParams& parserParams, std::vector<std::unique_ptr<::BSML::ComponentTypeWithData>>& componentInfo) const override
            {
                std::string markup = BuildMarkup(data);
                auto parsed = ::BSML::BSMLParser::parse(markup);
                if (parsed && parsed->root)
                {
                    parsed->root->HandleChildren(parent, parserParams, componentInfo);
                }
            }
        };

        class FilterBarMacro final : public TemplateMacro
        {
          public:
            PropMap get_props() const override
            {
                return {
                    {"segmentsWidth", {"segments-width"}},
                    {"searchable", {"searchable"}},
                    {"searchHint", {"search-hint"}}
                };
            }

          protected:
            std::string BuildMarkup(const std::map<std::string, std::string>& data) const override
            {
                auto findProp = [&](const char* key) -> std::string {
                    auto it = data.find(key);
                    return it != data.end() ? it->second : "";
                };
                std::string widthVal = findProp("segmentsWidth");
                std::string segmentsWidth = XmlEscape(widthVal.empty() ? "74" : widthVal);
                bool searchable = EqualsIgnoreCase(findProp("searchable"), "true");
                std::string hintVal = findProp("searchHint");
                std::string searchHint = XmlEscape(hintVal.empty() ? "Search" : hintVal);

                std::string searchControls;
                if (searchable)
                {
                    searchControls = fmt::format(
                        "\n    <ss-button id='_searchButton' on-click='OpenSearch' hover-hint='{}' icon='ScoreSaber.Resources.icons.search.png' text='Search' font-size='2.9' pref-width='20' pref-height='5.2' />"
                        "\n    <ss-button id='_clearSearchButton' active='false' on-click='ClearSearch' hover-hint='Clear search' icon='ScoreSaber.Resources.icons.close.png' pref-width='5.2' pref-height='5.2' />",
                        searchHint);
                }

                return fmt::format(
                    "<ss-row pref-width='120' pref-height='5.6' child-align='MiddleCenter' spacing='0'>\n"
                    "  <text-segments id='_filterSegments' select-cell='FilterSelected' pref-width='{}' pref-height='5.2' flexible-width='0' flexible-height='0' />{}\n"
                    "</ss-row>",
                    segmentsWidth,
                    searchControls);
            }
        };

        class PagedListMacro final : public TemplateMacro
        {
          public:
            PropMap get_props() const override
            {
                return {
                    {"id", {"id"}},
                    {"visibleCells", {"visible-cells"}},
                    {"cellSize", {"cell-size"}}
                };
            }

          protected:
            std::string BuildMarkup(const std::map<std::string, std::string>& data) const override
            {
                auto findOr = [&](const char* key, const char* fallback) -> std::string {
                    auto it = data.find(key);
                    return XmlEscape(it != data.end() && !it->second.empty() ? it->second : fallback);
                };
                std::string id = findOr("id", "list");
                std::string visibleCells = findOr("visibleCells", "8");
                std::string cellSize = findOr("cellSize", "6.6");
                return fmt::format(
                    "<ss-col pref-width='120' pref-height='61.2' spacing='0.4' child-align='UpperCenter'>\n"
                    "  <page-button id='_previousPageButton' direction='Up' pref-width='18' pref-height='3.8' on-click='PreviousPage' hover-hint='Previous page' />\n"
                    "  <stack pref-width='120' pref-height='52.8'>\n"
                    "    <ss-col id='_listContainer' active='false' pref-width='120' pref-height='52.8' child-align='UpperCenter'>\n"
                    "      <custom-list id='{}' list-width='120' visible-cells='{}' cell-size='{}' show-scrollbar='false' />\n"
                    "    </ss-col>\n"
                    "    <ss-col id='_loadingContainer' active='true' pref-width='120' pref-height='52.8' child-align='MiddleCenter'>\n"
                    "      <loading-indicator preserve-aspect='true' pref-width='7' pref-height='7' />\n"
                    "    </ss-col>\n"
                    "    <vertical id='_messageContainer' active='false' pref-width='120' pref-height='52.8' child-align='MiddleCenter'>\n"
                    "      <text id='_messageText' text='' font-size='3.2' color='~muted' align='Center' />\n"
                    "    </vertical>\n"
                    "  </stack>\n"
                    "  <page-button id='_nextPageButton' direction='Down' pref-width='18' pref-height='3.8' on-click='NextPage' hover-hint='Next page' />\n"
                    "</ss-col>",
                    id,
                    visibleCells,
                    cellSize);
            }
        };

        class ScoreSaberImageHandler final : public ::BSML::TypeHandler<HMUI::ImageView*>
        {
          public:
            PropMap get_props() const override
            {
                return {
                    {"ssShape", {"ss-shape"}},
                    {"ssRadius", {"ss-radius"}},
                    {"ssSkew", {"ss-skew"}},
                    {"ssOutlineColor", {"ss-outline-color"}}
                };
            }

            SetterMap get_setters() const override { return {}; }

            void HandleType(const ::BSML::ComponentTypeWithData& componentType, ::BSML::BSMLParserParams& parserParams) override
            {
                ::BSML::TypeHandler<HMUI::ImageView*>::HandleType(componentType, parserParams);
                auto* image = reinterpret_cast<HMUI::ImageView*>(componentType.component);
                const auto& data = componentType.data;

                if (auto shapeIt = data.find("ssShape"); shapeIt != data.end())
                {
                    std::optional<float> radius;
                    if (auto radiusIt = data.find("ssRadius"); radiusIt != data.end())
                    {
                        radius = StringParseHelper(radiusIt->second).tryParseFloat();
                    }
                    ApplyShape(image, shapeIt->second, radius);
                }

                if (auto skewIt = data.find("ssSkew"); skewIt != data.end())
                {
                    UIElements::Skew(image, static_cast<bool>(StringParseHelper(skewIt->second)) ? UIElements::DefaultSkew : 0.0f);
                }

                if (auto colorIt = data.find("ssOutlineColor"); colorIt != data.end())
                {
                    if (auto parsedColor = ::BSML::Utilities::ParseHTMLColorOpt(colorIt->second))
                    {
                        auto* outline = image->GetComponent<UnityEngine::UI::Outline*>();
                        if (!outline)
                        {
                            outline = image->get_gameObject()->AddComponent<UnityEngine::UI::Outline*>();
                        }
                        outline->set_effectColor(*parsedColor);
                        outline->set_effectDistance({0.16f, -0.16f});
                        outline->set_useGraphicAlpha(false);
                    }
                }
            }

          private:
            static void ApplyShape(HMUI::ImageView* image, std::string_view shape, std::optional<float> radius)
            {
                auto* materials = ResolveMaterials();
                if (!materials || !image)
                {
                    return;
                }
                if (shape == "rounded")
                {
                    materials->ConfigureRoundedRect(image, radius.value_or(0.9f));
                    UIElements::Skew(image);
                }
                else if (shape == "outlined")
                {
                    materials->ConfigureOutlinedRect(image, radius.value_or(0.9f));
                }
                else if (shape == "rank-card")
                {
                    materials->ConfigureRankCard(image);
                    UIElements::Skew(image);
                }
                else if (shape == "capsule")
                {
                    float height = radius.value_or(0.0f);
                    if (!radius.has_value())
                    {
                        auto* le = image->GetComponent<UnityEngine::UI::LayoutElement*>();
                        height = le ? le->get_preferredHeight() : 4.0f;
                    }
                    materials->ConfigureRoundedRect(image, ScoreSaberUIMaterials::CapsuleRadius(height));
                }
                else if (shape == "round-edge")
                {
                    image->set_material(materials->RoundedImageMaterial());
                }
            }
        };

        class ScoreSaberTextHandler final : public ::BSML::TypeHandler<HMUI::CurvedTextMeshPro*>
        {
          public:
            PropMap get_props() const override
            {
                return {
                    {"ssPrefWidth", {"ss-pref-width"}},
                    {"ssPrefHeight", {"ss-pref-height"}},
                    {"ssAutoSize", {"ss-auto-size"}},
                    {"ssFontMin", {"ss-font-min"}},
                    {"ssFontMax", {"ss-font-max"}}
                };
            }

            SetterMap get_setters() const override
            {
                auto getLayout = [](HMUI::CurvedTextMeshPro* text) {
                    auto* le = text->GetComponent<UnityEngine::UI::LayoutElement*>();
                    return le ? le : text->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
                };
                return {
                    {"ssPrefWidth", [getLayout](HMUI::CurvedTextMeshPro* text, const StringParseHelper& v) { getLayout(text)->set_preferredWidth(static_cast<float>(v)); }},
                    {"ssPrefHeight", [getLayout](HMUI::CurvedTextMeshPro* text, const StringParseHelper& v) { getLayout(text)->set_preferredHeight(static_cast<float>(v)); }},
                    {"ssAutoSize", [](HMUI::CurvedTextMeshPro* text, const StringParseHelper& v) { text->set_enableAutoSizing(static_cast<bool>(v)); }},
                    {"ssFontMin", [](HMUI::CurvedTextMeshPro* text, const StringParseHelper& v) { text->set_fontSizeMin(static_cast<float>(v)); }},
                    {"ssFontMax", [](HMUI::CurvedTextMeshPro* text, const StringParseHelper& v) { text->set_fontSizeMax(static_cast<float>(v)); }}
                };
            }
        };

        class ScoreSaberGridHandler final : public ::BSML::TypeHandler<ScoreSaberGrid*>
        {
          public:
            PropMap get_props() const override
            {
                return {{"columns", {"columns"}}};
            }

            SetterMap get_setters() const override
            {
                return {
                    {"columns", [](ScoreSaberGrid* grid, const StringParseHelper& v) {
                        if (auto* layout = grid->GetComponent<UnityEngine::UI::GridLayoutGroup*>())
                        {
                            layout->set_constraint(UnityEngine::UI::GridLayoutGroup::Constraint::FixedColumnCount);
                            layout->set_constraintCount(static_cast<int>(v));
                        }
                    }}
                };
            }
        };

        class ScoreSaberButtonHandler final : public ::BSML::TypeHandler<ScoreSaberButton*>
        {
          public:
            PropMap get_props() const override
            {
                return {
                    {"text", {"text"}},
                    {"icon", {"icon"}},
                    {"iconSize", {"icon-size"}},
                    {"fontSize", {"font-size"}},
                    {"textAlign", {"text-align"}},
                    {"textColor", {"text-color"}},
                    {"iconColor", {"icon-color"}},
                    {"spacing", {"spacing"}},
                    {"variant", {"variant"}},
                    {"radius", {"radius"}}
                };
            }

            SetterMap get_setters() const override
            {
                return {
                    {"text", [](ScoreSaberButton* b, const StringParseHelper& v) { b->ApplyText(v); }},
                    {"icon", [](ScoreSaberButton* b, const StringParseHelper& v) { b->ApplyIcon(v); }},
                    {"iconSize", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        float size = static_cast<float>(v);
                        if (b->IconLayout)
                        {
                            b->IconLayout->set_preferredWidth(size);
                            b->IconLayout->set_preferredHeight(size);
                        }
                    }},
                    {"fontSize", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        if (b->Label) b->Label->set_fontSize(static_cast<float>(v));
                    }},
                    {"textAlign", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        b->HasCustomAlignment = true;
                        if (b->Label) b->Label->set_alignment(ParseTextAlignment(v));
                    }},
                    {"textColor", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        if (auto c = ::BSML::Utilities::ParseHTMLColorOpt(v); c && b->Label) b->Label->set_color(*c);
                    }},
                    {"iconColor", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        if (auto c = ::BSML::Utilities::ParseHTMLColorOpt(v); c && b->Icon) b->Icon->set_color(*c);
                    }},
                    {"spacing", [](ScoreSaberButton* b, const StringParseHelper& v) {
                        if (b->Content) b->Content->set_spacing(static_cast<float>(v));
                    }}
                };
            }

            void HandleType(const ::BSML::ComponentTypeWithData& componentType, ::BSML::BSMLParserParams& parserParams) override
            {
                ::BSML::TypeHandler<ScoreSaberButton*>::HandleType(componentType, parserParams);
                auto* button = reinterpret_cast<ScoreSaberButton*>(componentType.component);
                const auto& data = componentType.data;

                auto variantIt = data.find("variant");
                auto radiusIt = data.find("radius");
                if (radiusIt == data.end() && button)
                {
                    UIElements::Skew(button->Background);
                    UIElements::Skew(button->Icon);
                    if (button->Label)
                    {
                        button->Label->set_fontStyle(static_cast<TMPro::FontStyles>(static_cast<int>(TMPro::FontStyles::Bold) | static_cast<int>(TMPro::FontStyles::Italic)));
                    }
                }
                if (variantIt == data.end() && radiusIt == data.end())
                {
                    return;
                }

                std::string variant = variantIt != data.end() ? variantIt->second : "outlined";
                float radius = radiusIt != data.end() ? StringParseHelper(radiusIt->second).tryParseFloat().value_or(0.9f) : 0.9f;
                auto* materials = ResolveMaterials();
                if (!materials || !button || !button->Background)
                {
                    return;
                }
                if (variant == "filled")
                {
                    materials->ConfigureRoundedRect(button->Background, radius);
                }
                else if (variant == "outlined")
                {
                    materials->ConfigureOutlinedRect(button->Background, radius);
                }
            }
        };

        class RealmSwitcherTag final : public ::BSML::BSMLTag
        {
          public:
            UnityEngine::GameObject* CreateObject(UnityEngine::Transform* parent) const override
            {
                constexpr float TriggerSize = 3.4f;
                auto* go = UnityEngine::GameObject::New_ctor("ScoreSaberRealmSwitcher");
                go->set_layer(5);
                auto* rect = go->AddComponent<UnityEngine::RectTransform*>();
                if (parent) rect->SetParent(parent, false);
                auto* le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
                le->set_preferredWidth(TriggerSize);
                le->set_preferredHeight(TriggerSize);
                auto* switcher = go->AddComponent<Features::Realms::RealmSwitcher*>();
                switcher->Parse();
                return go;
            }
        };

        bool registered = false;
    }

    void Register()
    {
        if (registered)
        {
            return;
        }
        registered = true;

        static ::BSML::BSMLNodeParser<RowTag> rowParser({"ss-row"});
        static ::BSML::BSMLNodeParser<ColumnTag> colParser({"ss-col"});
        static ::BSML::BSMLNodeParser<PillTag> pillParser({"ss-pill"});
        static ::BSML::BSMLNodeParser<CardTag> cardParser({"ss-card"});
        static ::BSML::BSMLNodeParser<SeparatorTag> sepParser({"ss-separator"});
        static ::BSML::BSMLNodeParser<GridTag> gridParser({"ss-grid"});
        static ::BSML::BSMLNodeParser<ButtonTag> buttonParser({"ss-button"});
        static ::BSML::BSMLNodeParser<RealmSwitcherTag> realmSwitcherParser({"ss-realm-switcher"});
        static ::BSML::BSMLNodeParser<PaletteMacro> paletteParser({"macro.ss-palette", "ss-palette"});
        static ::BSML::BSMLNodeParser<FilterBarMacro> filterBarParser({"macro.ss-filter-bar", "ss-filter-bar"});
        static ::BSML::BSMLNodeParser<PagedListMacro> pagedListParser({"macro.ss-paged-list", "ss-paged-list"});

        static ScoreSaberImageHandler imageHandler;
        static ScoreSaberTextHandler textHandler;
        static ScoreSaberGridHandler gridHandler;
        static ScoreSaberButtonHandler buttonHandler;
    }
}
