#include "Features/Replays/ReplayPlaybackContext.hpp"

#include "Features/Replays/ReplayStateRegistry.hpp"

#include <algorithm>

DEFINE_TYPE(ScoreSaber::ReplaySystem, ReplayPlaybackContext);

namespace ScoreSaber::ReplaySystem
{
    void ReplayPlaybackContext::ctor()
    {
        INVOKE_CTOR();
        UseCurrentState();
    }

    void ReplayPlaybackContext::UseCurrentState()
    {
        _beatmapLevel = ReplayStateRegistry::Current.currentBeatmapLevel.ptr();
        _playerName = ReplayStateRegistry::Current.currentPlayerName;
        _isLegacyReplay = ReplayStateRegistry::Current.isLegacyReplay;
        _isPlaybackEnabled = ReplayStateRegistry::Current.isPlaybackEnabled;
        _replayFile = ReplayStateRegistry::Current.loadedReplayFile;
    }

    bool ReplayPlaybackContext::IsPlaybackEnabled() const
    {
        return _isPlaybackEnabled;
    }

    bool ReplayPlaybackContext::IsModernPlaybackEnabled() const
    {
        return _isPlaybackEnabled && !_isLegacyReplay && _replayFile;
    }

    std::shared_ptr<ScoreSaber::Data::Private::ReplayFile> ReplayPlaybackContext::GetReplayFile() const
    {
        return _replayFile;
    }

    GlobalNamespace::BeatmapLevel* ReplayPlaybackContext::GetBeatmapLevel() const
    {
        return _beatmapLevel.ptr();
    }

    const std::u16string& ReplayPlaybackContext::GetPlayerName() const
    {
        return _playerName;
    }

    bool ReplayPlaybackContext::HasModifier(std::string_view modifier) const
    {
        if (!_replayFile || !_replayFile->metadata)
        {
            return false;
        }

        return std::find(_replayFile->metadata->Modifiers.begin(), _replayFile->metadata->Modifiers.end(), modifier) != _replayFile->metadata->Modifiers.end();
    }
}
