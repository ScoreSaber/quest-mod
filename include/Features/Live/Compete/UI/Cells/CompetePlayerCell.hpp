#pragma once
#include <System/Object.hpp>

#include "Core/Presentation/ScoreSaberUIMaterials.hpp"
#include "Features/Live/Compete/Domain/CompetePlayer.hpp"

#include <bsml/shared/BSML/Components/CustomCellTableCell.hpp>
#include <custom-types/shared/macros.hpp>

#include <functional>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Live::Compete::UI::Cells, CompetePlayerCell, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::Presentation::ScoreSaberUIMaterials*, _materials);

    DECLARE_INSTANCE_METHOD(void, Setup, BSML::CustomCellTableCell* cell);
    DECLARE_INSTANCE_METHOD(void, Reused, BSML::CustomCellTableCell* cell);
    DECLARE_INSTANCE_METHOD(void, Select, BSML::CustomCellTableCell* cell);
    DECLARE_CTOR(ctor);

  public:
    static CompetePlayerCell* Create(Domain::CompetePlayer player, Core::Presentation::ScoreSaberUIMaterials* materials,
                                     std::function<void(const std::string&, const std::string&)> profileClicked);

    Domain::CompetePlayer player;

  private:
    std::function<void(const std::string&, const std::string&)> _profileClicked;

    void Apply(BSML::CustomCellTableCell* cell, bool firstSetup);
    void ProfileClicked();
};
