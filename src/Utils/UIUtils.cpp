#include "Utils/UIUtils.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Utils/StrippedMethods.hpp"
#include "Utils/WebUtils.hpp"

#include <HMUI/ImageView.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Sprite.hpp>
#include <UnityEngine/UI/LayoutElement.hpp>
#include <bsml/shared/BSML-Lite.hpp>
#include <bsml/shared/BSML/SharedCoroutineStarter.hpp>
#include <paper2_scotland2/shared/string_convert.hpp>

using namespace HMUI;
using namespace UnityEngine;
using namespace UnityEngine::UI;
using namespace BSML;
using namespace BSML::Lite;

#define SetPreferredSize(identifier, width, height)                                         \
    auto layout##identifier = identifier->gameObject->GetComponent<LayoutElement*>(); \
    if (!layout##identifier)                                                                \
        layout##identifier = identifier->gameObject->AddComponent<LayoutElement*>();  \
    layout##identifier->preferredWidth = width;                                          \
    layout##identifier->preferredHeight = height

#define SocialButton(identifier, label)                                                                                                                                                        \
    std::string str##identifier = member.get_##identifier();                                                                                                                                 \
    if (str##identifier != "")                                                                                                                                                               \
    {                                                                                                                                                                                        \
        auto identifier##_sprite = ScoreSaber::Core::Presentation::ScoreSaberAssets::LoadSprite("ScoreSaber.Resources." #identifier ".png");                                                 \
        auto btn##identifier = CreateClickableImage(socialHorizontal->transform, identifier##_sprite, [str##identifier]() { StrippedMethods::UnityEngine::Application::OpenURL(str##identifier); }, {0, 0}, {0, 0}); \
        ScoreSaber::Features::Leaderboards::UI::UIElements::Skew(btn##identifier);                                                                                                                                   \
        SetPreferredSize(btn##identifier, 3, 3);                                                                                                                                             \
        AddHoverHint(btn##identifier->gameObject, label " (opens in browser)");                                                                                                                \
    }

#define BeginCoroutine(method) BSML::SharedCoroutineStarter::StartCoroutine(custom_types::Helpers::CoroutineHelper::New(method))

namespace UIUtils
{
    UnityEngine::UI::HorizontalLayoutGroup* CreateTeamMemberLayout(UnityEngine::Transform* parent, TeamUtils::TeamMember& member)
    {
        auto horizontal = CreateHorizontalLayoutGroup(parent);
        SetPreferredSize(horizontal, 32, 14);
        horizontal->spacing = 2.0f;
        horizontal->childAlignment = TextAnchor::MiddleLeft;
        horizontal->childForceExpandWidth = false;
        horizontal->childForceExpandHeight = false;
        auto url = member.get_profilePicture();
        auto image = CreateImage(horizontal->transform, ScoreSaber::Core::Presentation::ScoreSaberAssets::LoadSprite("ScoreSaber.Resources.user.png"), Vector2(0, 0), Vector2(0, 0));
        if (url.ends_with(".gif"))
        {
            BeginCoroutine(WebUtils::WaitForGifDownload(url, image));
        }
        else
        {
            BeginCoroutine(WebUtils::WaitForImageDownload(url, image));
        }
        SetPreferredSize(image, 11, 11);
        image->preserveAspect = true;
        ScoreSaber::Features::Leaderboards::UI::UIElements::Skew(image);

        auto infoVertical = CreateVerticalLayoutGroup(horizontal->transform);
        infoVertical->childForceExpandHeight = false;
        infoVertical->childAlignment = TextAnchor::MiddleLeft;
        infoVertical->spacing = 1.0f;
        SetPreferredSize(infoVertical, 18, 12);
        auto nameVertical = CreateVerticalLayoutGroup(infoVertical->transform);
        SetPreferredSize(nameVertical, 18, 5);
        auto socialHorizontal = CreateHorizontalLayoutGroup(infoVertical->transform);
        socialHorizontal->childAlignment = TextAnchor::MiddleLeft;
        socialHorizontal->childForceExpandWidth = false;
        socialHorizontal->childForceExpandHeight = false;
        socialHorizontal->spacing = 1.0f;
        SetPreferredSize(socialHorizontal, 18, 4);

        auto nameText = CreateText(nameVertical->transform, Paper::StringConvert::from_utf8(member.get_name()));
        SocialButton(discord, "Discord");
        SocialButton(github, "GitHub");
        SocialButton(twitch, "Twitch");
        SocialButton(twitter, "Twitter");
        SocialButton(youtube, "YouTube");
        return horizontal;
    }
} // namespace UIUtils
