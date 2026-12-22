#pragma once

#include <string>
#include <string_view>

namespace ScoreSaber::Core::Presentation::PlayerPresentation
{
    struct CrownDetails
    {
        std::string image;
        std::string description;
    };

    std::string GetLoginSuccessText(std::string_view playerId);
    CrownDetails GetCrownDetails(std::string_view playerId);
}
