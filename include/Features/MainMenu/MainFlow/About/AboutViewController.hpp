#pragma once

#include "Utils/Event.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ViewController.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::MainMenu::MainFlow::About, AboutViewController, HMUI::ViewController) {
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _versionText);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _scoreSaberImage);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _bsmgImage);

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling);
    DECLARE_INSTANCE_METHOD(void, TeamClicked);
    DECLARE_INSTANCE_METHOD(void, WebsiteClicked);
    DECLARE_INSTANCE_METHOD(void, DiscordClicked);
    DECLARE_INSTANCE_METHOD(void, TwitterClicked);
    DECLARE_INSTANCE_METHOD(void, PatreonClicked);
    DECLARE_INSTANCE_METHOD(void, WikiClicked);
    DECLARE_INSTANCE_METHOD(void, BsmgDiscordClicked);
    DECLARE_INSTANCE_METHOD(void, BsmgWikiClicked);
    DECLARE_INSTANCE_METHOD(void, BsmgPatreonClicked);
    DECLARE_INSTANCE_METHOD(void, ScoreSaberImageClicked);
    DECLARE_INSTANCE_METHOD(void, BsmgImageClicked);
    DECLARE_CTOR(ctor);

  public:
    Utils::Event<> TeamSelected;

  private:
    std::shared_ptr<BSML::BSMLParser> _parser;
    int _scoreSaberCounter = 0;
    int _bsmgCounter = 0;
};
