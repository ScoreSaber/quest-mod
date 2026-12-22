#include "Features/MainMenu/MainFlow/About/AboutViewController.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Core/Presentation/ScoreSaberAssets.hpp"
#include "assets.hpp"

#include <UnityEngine/Application.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>

DEFINE_TYPE(ScoreSaber::Features::MainMenu::MainFlow::About, AboutViewController);

namespace ScoreSaber::Features::MainMenu::MainFlow::About
{
    void AboutViewController::ctor()
    {
        INVOKE_CTOR();
    }

    void AboutViewController::DidActivate(bool firstActivation, bool, bool)
    {
        if (firstActivation)
        {
            _parser = BSML::parse_and_construct(IncludedAssets::AboutViewController_bsml, get_transform(), this);
            if (_versionText)
            {
                _versionText->set_text(StringW(fmt::format("v{}", VERSION)));
            }
        }
    }

    void AboutViewController::TeamClicked() { TeamSelected.Invoke(); }
    void AboutViewController::WebsiteClicked() { UnityEngine::Application::OpenURL(StringW(Core::Api::ScoreSaberUrls::WebsiteBaseUrl)); }
    void AboutViewController::DiscordClicked() { UnityEngine::Application::OpenURL("https://bit.ly/350Fd7Y"); }
    void AboutViewController::TwitterClicked() { UnityEngine::Application::OpenURL("https://bit.ly/3b0aN9x"); }
    void AboutViewController::PatreonClicked() { UnityEngine::Application::OpenURL("https://bit.ly/3nXRT6S"); }
    void AboutViewController::WikiClicked() { UnityEngine::Application::OpenURL(StringW(Core::Api::ScoreSaberUrls::RankingSystemWikiUrl)); }
    void AboutViewController::BsmgDiscordClicked() { UnityEngine::Application::OpenURL("https://bit.ly/3pP8F91"); }
    void AboutViewController::BsmgWikiClicked() { UnityEngine::Application::OpenURL("https://bit.ly/3rGGsme"); }
    void AboutViewController::BsmgPatreonClicked() { UnityEngine::Application::OpenURL("https://bit.ly/34ZRmdb"); }

    void AboutViewController::ScoreSaberImageClicked()
    {
        ++_scoreSaberCounter;
        if (_scoreSaberCounter == 5)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_scoreSaberImage, "ScoreSaber.Resources.logo-flushed.png");
        }
        else if (_scoreSaberCounter == 10)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_scoreSaberImage, "ScoreSaber.Resources.logo-large.png");
            _scoreSaberCounter = 0;
        }
    }

    void AboutViewController::BsmgImageClicked()
    {
        ++_bsmgCounter;
        if (_bsmgCounter == 5)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_bsmgImage, "ScoreSaber.Resources.cmb.png");
        }
        else if (_bsmgCounter == 10)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_bsmgImage, "ScoreSaber.Resources.cmb-blush.png");
        }
        else if (_bsmgCounter == 15)
        {
            Core::Presentation::ScoreSaberAssets::SetImageResource(_bsmgImage, "ScoreSaber.Resources.bsmg.jpg");
            _bsmgCounter = 0;
        }
    }
}
