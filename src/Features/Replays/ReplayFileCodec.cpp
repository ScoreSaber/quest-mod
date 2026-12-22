#include "Features/Replays/ReplayFileCodec.hpp"

#include "Features/Replays/Format/ReplayReader.hpp"
#include "Features/Replays/Format/ReplayWriter.hpp"

namespace ScoreSaber::ReplaySystem::ReplayFileCodec
{
    std::shared_ptr<ScoreSaber::Data::Private::ReplayFile> Read(const std::vector<char>& replay)
    {
        return ScoreSaber::Data::Private::ReplayReader::Read(replay);
    }

    std::vector<char> Write(const std::shared_ptr<ScoreSaber::Data::Private::ReplayFile>& replay)
    {
        return ScoreSaber::Data::Private::ReplayWriter::Write(replay);
    }
}
