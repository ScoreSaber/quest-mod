#pragma once

#include "Features/Replays/Format/ReplayFile.hpp"

#include <memory>
#include <vector>

namespace ScoreSaber::Data::Private::ReplayWriter
{
    std::vector<char> Write(std::shared_ptr<ReplayFile> file);
} // namespace ScoreSaber::Data::Private::ReplayWriter
