#pragma once

#include "Features/Live/Protocol/Generated/Common.hpp"

#include <vector>

namespace ScoreSaber::Features::Live::Ludus::Services::LudusInstalledMods
{
    std::vector<::ScoreSaber::Live::V1::LiveMod> List();
}
