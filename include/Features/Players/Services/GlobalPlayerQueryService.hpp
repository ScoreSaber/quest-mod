#pragma once

#include "Features/Players/Domain/GlobalPlayerPage.hpp"

#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Players::Services, GlobalPlayerQueryService, Il2CppObject) {
    DECLARE_CTOR(ctor);

  public:
    static constexpr int PageSize = 8;

    ScoreSaber::Data::GlobalPlayerPage GetPlayerPage(ScoreSaber::Data::GlobalPlayerScope scope, int page, const std::string& search = "");
};
