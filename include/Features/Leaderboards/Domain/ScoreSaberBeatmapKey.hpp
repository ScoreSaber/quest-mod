#pragma once

#include <GlobalNamespace/BeatmapDifficulty.hpp>
#include <GlobalNamespace/BeatmapKey.hpp>
#include <beatsaber-hook/shared/stringw.hpp>
#include <optional>
#include <string>

namespace ScoreSaber::Utils::ScoreSaberBeatmapKey
{
    bool IsCustomLevel(GlobalNamespace::BeatmapKey beatmapKey);
    bool IsCustomLevelId(const std::string& levelId);
    bool IsWip(GlobalNamespace::BeatmapKey beatmapKey);
    bool IsWipLevelId(const std::string& levelId);
    bool IsSupported(GlobalNamespace::BeatmapKey beatmapKey);
    std::optional<std::string> TryGetSongHash(GlobalNamespace::BeatmapKey beatmapKey);
    std::optional<std::string> TryGetSongHash(const std::string& levelId);
    std::string GetSongHash(GlobalNamespace::BeatmapKey beatmapKey);
    GlobalNamespace::BeatmapDifficulty ToBeatmapDifficulty(int rating);
    int ToDifficultyRating(GlobalNamespace::BeatmapKey beatmapKey);
    std::string GetCharacteristicName(GlobalNamespace::BeatmapKey beatmapKey);
    std::string ToGameMode(GlobalNamespace::BeatmapKey beatmapKey);
    std::string ToCharacteristicName(const std::string& gameMode);
} // namespace ScoreSaber::Utils::ScoreSaberBeatmapKey
