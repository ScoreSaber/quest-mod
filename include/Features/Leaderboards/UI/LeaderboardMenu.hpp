#pragma once
#include <System/Object.hpp>

#include "Core/Presentation/UIAnimator.hpp"
#include "Utils/Event.hpp"

#include <HMUI/ModalView.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <bsml/shared/BSML/Components/ClickableImage.hpp>
#include <bsml/shared/BSML/Parsing/BSMLParser.hpp>
#include <custom-types/shared/macros.hpp>

#include <memory>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, LeaderboardMenu, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::UIAnimator*, _animator);
    DECLARE_INSTANCE_FIELD_PRIVATE(HMUI::ModalView*, _modal);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _profileRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _rankingsRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _competeRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _settingsRow);
    DECLARE_INSTANCE_FIELD_PRIVATE(BSML::ClickableImage*, _aboutRow);

    DECLARE_INSTANCE_METHOD(void, ClickedProfile);
    DECLARE_INSTANCE_METHOD(void, ClickedRankings);
    DECLARE_INSTANCE_METHOD(void, ClickedCompete);
    DECLARE_INSTANCE_METHOD(void, ClickedSettings);
    DECLARE_INSTANCE_METHOD(void, ClickedAbout);
    DECLARE_CTOR(ctor, Core::Presentation::UIAnimator* animator);

  public:
    Utils::Event<> ProfileSelected;
    Utils::Event<> RankingsSelected;
    Utils::Event<> CompeteSelected;
    Utils::Event<> SettingsSelected;
    Utils::Event<> AboutSelected;

    void Show(UnityEngine::RectTransform* button, bool competeVisible, bool profileVisible = true);
    void Hide(bool animated = false);

  private:
    static void DisableChildRaycasts(BSML::ClickableImage* row);
    std::shared_ptr<BSML::BSMLParser> _parser;
};
