#pragma once

#include "Features/Replays/Format/ReplayFile.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ScoreSaber::Data::Private::ReplayExtensionPayloads
{
    inline constexpr std::string_view PlaySettingsExtension = "scoresaber.play-settings";
    inline constexpr std::string_view PauseEventsExtension = "scoresaber.pause-events";
    inline constexpr std::string_view WallEventsExtension = "scoresaber.wall-events";
    inline constexpr std::string_view ControllerOffsetsExtension = "scoresaber.controller-offsets";
    inline constexpr std::string_view HsvConfigExtension = "scoresaber.hsv-config";

    struct ReplayExtensionEntry
    {
        std::string Id;
        int Version;
        std::vector<char> Payload;
    };

    bool HasFileExtensions(const ReplayFile& file);
    std::vector<ReplayExtensionEntry> CreateFileExtensions(const ReplayFile& file);
    std::vector<ReplayExtensionEntry> CreateStartExtensions(const Metadata& metadata, const std::vector<char>& hsvConfig);
    ReplayExtensionEntry CreatePauseEvents(const std::vector<PauseEvent>& pauseEvents);
    ReplayExtensionEntry CreateWallEvents(const std::vector<WallEvent>& wallEvents);
} // namespace ScoreSaber::Data::Private::ReplayExtensionPayloads
