#pragma once

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Realms/RealmSelection.hpp"

#include <HMUI/ModalView.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <cstdint>
#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Realms, RealmSwitcher, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(HMUI::ModalView*, modal);
    DECLARE_INSTANCE_FIELD(BSML::ClickableImage*, trigger);
    DECLARE_INSTANCE_FIELD(Core::Presentation::BSML::ScoreSaberButton*, main);
    DECLARE_INSTANCE_FIELD(Core::Presentation::BSML::ScoreSaberButton*, ppv3);
    DECLARE_INSTANCE_FIELD_PRIVATE(RealmSelection*, _realms);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::GameSessionService*, _sessions);

    DECLARE_INSTANCE_METHOD(void, open);
    DECLARE_INSTANCE_METHOD(void, SelectMain);
    DECLARE_INSTANCE_METHOD(void, SelectPPv3);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    void Hide(bool animated = false);
    void Parse();

  private:
    void Render();

    std::shared_ptr<BSML::BSMLParser> _parser;
    uint64_t _changedToken = 0;
    uint64_t _accessChangedToken = 0;
};
