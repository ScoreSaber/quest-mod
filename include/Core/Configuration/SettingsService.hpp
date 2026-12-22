#pragma once
#include <System/Object.hpp>

#include "Data/Private/Settings.hpp"

#include <GlobalNamespace/BeatmapKey.hpp>
#include <System/zzzz__Object_def.hpp>
#include <UnityEngine/Vector3.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::Configuration, SettingsService, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    void Load();
    void Save();

    std::string ReplayPath() const;
    std::string ReplayPathFor(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapKey beatmapKey) const;
    std::string ReplayPathFor(const std::string& playerId, const std::string& songHash, const std::string& difficulty, const std::string& characteristic) const;
    static std::string ReplayFileNameFor(const std::string& playerId, const std::string& songHash, GlobalNamespace::BeatmapDifficulty difficulty, const std::string& characteristic, const std::string& suffix = "");

    bool Shows(Data::Private::LeaderboardElement element) const;
    void SetShown(Data::Private::LeaderboardElement element, bool shown);
    Data::Private::PersonalBestRowMode PersonalBestRowMode() const;
    void SetPersonalBestRowMode(Data::Private::PersonalBestRowMode mode);
    bool ShowLocalPlayerRank() const;
    void SetShowLocalPlayerRank(bool value);
    bool HideNAScoresFromLeaderboard() const;
    void SetHideNAScoresFromLeaderboard(bool value);
    std::string LocationFilterMode() const;
    void SetLocationFilterMode(std::string value);
    bool EnableCountryLeaderboards() const;
    void SetEnableCountryLeaderboards(bool value);
    bool SaveLocalReplays() const;
    void SetSaveLocalReplays(bool value);
    bool ReplayOverrideHandedness() const;
    void SetReplayOverrideHandedness(bool value);
    bool UseRecordedPlayerSettings() const;
    void SetUseRecordedPlayerSettings(bool value);
    bool ShareHsvProfiles() const;
    void SetShareHsvProfiles(bool value);
    bool PublicLivePresenceOptOut() const;
    void SetPublicLivePresenceOptOut(bool value);
    bool LiveChatOverlayEnabled() const;
    void SetLiveChatOverlayEnabled(bool value);
    bool LiveChatOverlayAlwaysShow() const;
    void SetLiveChatOverlayAlwaysShow(bool value);
    bool LiveChatOverlayGameplayEnabled() const;
    void SetLiveChatOverlayGameplayEnabled(bool value);
    float LiveChatOverlayScale() const;
    void SetLiveChatOverlayScale(float value);
    float LiveChatOverlayTextScale() const;
    void SetLiveChatOverlayTextScale(float value);
    bool LiveChatOverlayLocked() const;
    void SetLiveChatOverlayLocked(bool value);
    bool HasCustomLiveChatOverlayPose() const;
    void SetCustomLiveChatOverlayPose(UnityEngine::Vector3 pos, UnityEngine::Vector3 rot);
    void ClearCustomLiveChatOverlayPose(UnityEngine::Vector3 defaultPos, UnityEngine::Vector3 defaultRot);
    UnityEngine::Vector3 LiveChatOverlayPos() const;
    UnityEngine::Vector3 LiveChatOverlayRot() const;
};
