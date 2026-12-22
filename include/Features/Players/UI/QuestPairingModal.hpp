#pragma once
#include <beatsaber-hook/shared/stringw.hpp>

#include "Core/Presentation/BSML/ScoreSaberBSML.hpp"

#include <HMUI/CurvedTextMeshPro.hpp>
#include <HMUI/ModalView.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/MonoBehaviour.hpp>
#include <UnityEngine/Transform.hpp>
#include <bsml/shared/BSML/Components/Keyboard/ModalKeyboard.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Players::UI, QuestPairingModal, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(HMUI::ModalView*, modal);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _codeDisplayText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _countText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _hintText);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::CurvedTextMeshPro*, _statusText);
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityEngine::GameObject*, _spinner);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _closeButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _openBrowserButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _typeButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _pasteButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _clearButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::BSML::ScoreSaberButton*, _signInButton);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ModalKeyboard*, pairingKeyboard);

    DECLARE_INSTANCE_METHOD(StringW, get_pairingCode);
    DECLARE_INSTANCE_METHOD(void, set_pairingCode, StringW value);
    DECLARE_INSTANCE_METHOD(void, OpenKeyboard);
    DECLARE_INSTANCE_METHOD(void, CodeEntered, StringW value);
    DECLARE_INSTANCE_METHOD(void, PasteCode);
    DECLARE_INSTANCE_METHOD(void, ClearCode);
    DECLARE_INSTANCE_METHOD(void, SubmitCode);
    DECLARE_INSTANCE_METHOD(void, OpenPairingPage);
    DECLARE_INSTANCE_METHOD(void, Close);
    DECLARE_INSTANCE_METHOD(void, OnDestroy);
    DECLARE_CTOR(ctor);

  public:
    static QuestPairingModal* Create(UnityEngine::Transform* parent);
    void Show();
    void Hide(bool animated = false);

    // fired on the main thread after a successful pairing + sign-in
    std::function<void()> onPaired;

  private:
    void Initialize(UnityEngine::Transform* parent);
    void SetCode(const std::string& value);
    void SetStatus(const std::string& value, UnityEngine::Color color);
    void RefreshCodeState();
    void ApplyButtonStates(bool codeValid);

    std::shared_ptr<BSML::BSMLParser> _parser;
    std::string _pairingCode;
    bool _busy = false;
    uint64_t _sessionGen = 0;
};
