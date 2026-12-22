#pragma once
#include <System/Object.hpp>

#include "Features/Replays/Format/ReplayFile.hpp"
#include "Utils/SafePtr.hpp"

#include <GlobalNamespace/BeatmapLevel.hpp>
#include <System/zzzz__Object_def.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <memory>
#include <string>
#include <string_view>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem, ReplayPlaybackContext, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    void UseCurrentState();
    bool IsPlaybackEnabled() const;
    bool IsModernPlaybackEnabled() const;
    std::shared_ptr<ScoreSaber::Data::Private::ReplayFile> GetReplayFile() const;
    GlobalNamespace::BeatmapLevel* GetBeatmapLevel() const;
    const std::u16string& GetPlayerName() const;
    bool HasModifier(std::string_view modifier) const;

  private:
    SafePtr<GlobalNamespace::BeatmapLevel> _beatmapLevel;
    std::u16string _playerName;
    bool _isLegacyReplay = false;
    bool _isPlaybackEnabled = false;
    std::shared_ptr<ScoreSaber::Data::Private::ReplayFile> _replayFile;
};
