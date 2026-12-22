#include "Core/Configuration/SettingsService.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"
#include "Services/FileService.hpp"
#include "static.hpp"

#include <GlobalNamespace/BeatmapDifficultySerializedMethods.hpp>

#include <utility>

DEFINE_TYPE(ScoreSaber::Core::Configuration, SettingsService);

namespace ScoreSaber::Core::Configuration
{
    void SettingsService::ctor()
    {
        INVOKE_CTOR();
    }

    void SettingsService::Load()
    {
        Data::Private::Settings::LoadSettings();
    }

    void SettingsService::Save()
    {
        Data::Private::Settings::SaveSettings();
    }

    std::string SettingsService::ReplayPath() const { return Static::REPLAY_DIR; }

    std::string SettingsService::ReplayPathFor(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapKey beatmapKey) const
    {
        std::string difficulty = GlobalNamespace::BeatmapDifficultySerializedMethods::SerializedName(beatmapKey.difficulty);
        std::string characteristic = ScoreSaber::Utils::ScoreSaberBeatmapKey::GetCharacteristicName(beatmapKey);
        if (characteristic.empty())
        {
            characteristic = "Unknown";
        }
        return ReplayPathFor(playerId, songHash, difficulty, characteristic);
    }

    std::string SettingsService::ReplayPathFor(const std::string& playerId, const std::string& songHash, const std::string& difficulty, const std::string& characteristic) const
    {
        return ReplayPath() + "/" +
               Services::FileService::SanitizeReplayFileNameComponent(playerId, 80) + "-" +
               Services::FileService::SanitizeReplayFileNameComponent(songHash, 80) + "-" +
               Services::FileService::SanitizeReplayFileNameComponent(difficulty, 40) + "-" +
               Services::FileService::SanitizeReplayFileNameComponent(characteristic, 80) + ".dat";
    }

    std::string SettingsService::ReplayFileNameFor(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapDifficulty difficulty, const std::string& characteristic, const std::string& suffix)
    {
        std::string diffName = "ExpertPlus";
        switch (difficulty)
        {
            case GlobalNamespace::BeatmapDifficulty::Easy: diffName = "Easy"; break;
            case GlobalNamespace::BeatmapDifficulty::Normal: diffName = "Normal"; break;
            case GlobalNamespace::BeatmapDifficulty::Hard: diffName = "Hard"; break;
            case GlobalNamespace::BeatmapDifficulty::Expert: diffName = "Expert"; break;
            case GlobalNamespace::BeatmapDifficulty::ExpertPlus: diffName = "ExpertPlus"; break;
            default: diffName = "ExpertPlus"; break;
        }
        std::string base = Services::FileService::SanitizeReplayFileNameComponent(playerId, 80) + "-" +
                           Services::FileService::SanitizeReplayFileNameComponent(songHash, 80) + "-" +
                           Services::FileService::SanitizeReplayFileNameComponent(diffName, 40) + "-" +
                           Services::FileService::SanitizeReplayFileNameComponent(characteristic, 80);
        if (!suffix.empty())
        {
            base += "-" + Services::FileService::SanitizeReplayFileNameComponent(suffix, 64);
        }
        return base + ".dat";
    }

    bool SettingsService::Shows(Data::Private::LeaderboardElement element) const { return Data::Private::Settings::Shows(element); }
    void SettingsService::SetShown(Data::Private::LeaderboardElement element, bool shown) { Data::Private::Settings::SetShown(element, shown); }
    Data::Private::PersonalBestRowMode SettingsService::PersonalBestRowMode() const { return Data::Private::Settings::personalBestRowMode; }
    void SettingsService::SetPersonalBestRowMode(Data::Private::PersonalBestRowMode mode) { Data::Private::Settings::personalBestRowMode = mode; }
    bool SettingsService::ShowLocalPlayerRank() const { return Data::Private::Settings::showLocalPlayerRank; }
    void SettingsService::SetShowLocalPlayerRank(bool value) { Data::Private::Settings::showLocalPlayerRank = value; }
    bool SettingsService::HideNAScoresFromLeaderboard() const { return Data::Private::Settings::hideNAScoresFromLeaderboard; }
    void SettingsService::SetHideNAScoresFromLeaderboard(bool value) { Data::Private::Settings::hideNAScoresFromLeaderboard = value; }
    std::string SettingsService::LocationFilterMode() const { return Data::Private::Settings::locationFilterMode; }
    void SettingsService::SetLocationFilterMode(std::string value) { Data::Private::Settings::locationFilterMode = std::move(value); }
    bool SettingsService::EnableCountryLeaderboards() const { return Data::Private::Settings::enableCountryLeaderboards; }
    void SettingsService::SetEnableCountryLeaderboards(bool value) { Data::Private::Settings::enableCountryLeaderboards = value; }
    bool SettingsService::SaveLocalReplays() const { return Data::Private::Settings::saveLocalReplays; }
    void SettingsService::SetSaveLocalReplays(bool value) { Data::Private::Settings::saveLocalReplays = value; }
    bool SettingsService::ReplayOverrideHandedness() const { return Data::Private::Settings::replayOverrideHandedness; }
    void SettingsService::SetReplayOverrideHandedness(bool value) { Data::Private::Settings::replayOverrideHandedness = value; }
    bool SettingsService::UseRecordedPlayerSettings() const { return Data::Private::Settings::useRecordedPlayerSettings; }
    void SettingsService::SetUseRecordedPlayerSettings(bool value) { Data::Private::Settings::useRecordedPlayerSettings = value; }
    bool SettingsService::ShareHsvProfiles() const { return Data::Private::Settings::shareHsvProfiles; }
    void SettingsService::SetShareHsvProfiles(bool value) { Data::Private::Settings::shareHsvProfiles = value; }
    bool SettingsService::PublicLivePresenceOptOut() const { return Data::Private::Settings::publicLivePresenceOptOut; }
    void SettingsService::SetPublicLivePresenceOptOut(bool value) { Data::Private::Settings::publicLivePresenceOptOut = value; }
    bool SettingsService::LiveChatOverlayEnabled() const { return Data::Private::Settings::liveChatOverlayEnabled; }
    void SettingsService::SetLiveChatOverlayEnabled(bool value) { Data::Private::Settings::liveChatOverlayEnabled = value; }
    bool SettingsService::LiveChatOverlayAlwaysShow() const { return Data::Private::Settings::liveChatOverlayAlwaysShow; }
    void SettingsService::SetLiveChatOverlayAlwaysShow(bool value) { Data::Private::Settings::liveChatOverlayAlwaysShow = value; }
    bool SettingsService::LiveChatOverlayGameplayEnabled() const { return Data::Private::Settings::liveChatOverlayGameplayEnabled; }
    void SettingsService::SetLiveChatOverlayGameplayEnabled(bool value) { Data::Private::Settings::liveChatOverlayGameplayEnabled = value; }
    float SettingsService::LiveChatOverlayScale() const { return Data::Private::Settings::liveChatOverlayScale; }
    void SettingsService::SetLiveChatOverlayScale(float value) { Data::Private::Settings::liveChatOverlayScale = value; }
    float SettingsService::LiveChatOverlayTextScale() const { return Data::Private::Settings::liveChatOverlayTextScale; }
    void SettingsService::SetLiveChatOverlayTextScale(float value) { Data::Private::Settings::liveChatOverlayTextScale = value; }
    bool SettingsService::LiveChatOverlayLocked() const { return Data::Private::Settings::liveChatOverlayLocked; }
    void SettingsService::SetLiveChatOverlayLocked(bool value) { Data::Private::Settings::liveChatOverlayLocked = value; }
    bool SettingsService::HasCustomLiveChatOverlayPose() const { return Data::Private::Settings::hasCustomLiveChatOverlayPose; }

    void SettingsService::SetCustomLiveChatOverlayPose(UnityEngine::Vector3 pos, UnityEngine::Vector3 rot)
    {
        Data::Private::Settings::hasCustomLiveChatOverlayPose = true;
        Data::Private::Settings::liveChatOverlayPosX = pos.x;
        Data::Private::Settings::liveChatOverlayPosY = pos.y;
        Data::Private::Settings::liveChatOverlayPosZ = pos.z;
        Data::Private::Settings::liveChatOverlayRotX = rot.x;
        Data::Private::Settings::liveChatOverlayRotY = rot.y;
        Data::Private::Settings::liveChatOverlayRotZ = rot.z;
    }

    void SettingsService::ClearCustomLiveChatOverlayPose(UnityEngine::Vector3 defaultPos, UnityEngine::Vector3 defaultRot)
    {
        Data::Private::Settings::hasCustomLiveChatOverlayPose = false;
        Data::Private::Settings::liveChatOverlayPosX = defaultPos.x;
        Data::Private::Settings::liveChatOverlayPosY = defaultPos.y;
        Data::Private::Settings::liveChatOverlayPosZ = defaultPos.z;
        Data::Private::Settings::liveChatOverlayRotX = defaultRot.x;
        Data::Private::Settings::liveChatOverlayRotY = defaultRot.y;
        Data::Private::Settings::liveChatOverlayRotZ = defaultRot.z;
    }

    UnityEngine::Vector3 SettingsService::LiveChatOverlayPos() const
    {
        return {Data::Private::Settings::liveChatOverlayPosX, Data::Private::Settings::liveChatOverlayPosY, Data::Private::Settings::liveChatOverlayPosZ};
    }

    UnityEngine::Vector3 SettingsService::LiveChatOverlayRot() const
    {
        return {Data::Private::Settings::liveChatOverlayRotX, Data::Private::Settings::liveChatOverlayRotY, Data::Private::Settings::liveChatOverlayRotZ};
    }
}
