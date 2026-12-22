#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace ScoreSaber::Data::Private
{
    enum class PersonalBestRowMode
    {
        Always,
        HideWhenListed,
        Hidden,
    };

    enum class LeaderboardElement
    {
        Flags,
        Avatars,
        Devices,
        Accuracy,
        PP,
        Combo,
        PersonalBest,
        StatusChip,
        ProfileRanks,
        ProfileDevices,
        Score,
        Modifiers,
        ScoreAge,
    };

    struct SpectatorPose
    {
        float x;
        float y;
        float z;

        SpectatorPose(float x, float y, float z);
    };

    struct SpectatorPoseRoot
    {
        std::string name;
        SpectatorPose spectatorPose;

        SpectatorPoseRoot(SpectatorPose spectatorPose, std::string name);
    };

    namespace Settings
    {
        extern int fileVersion;
        extern std::unordered_set<std::string> ppv3Players;
        extern std::unordered_set<std::string> mainRealmPlayers;
        extern bool showLocalPlayerRank;
        extern bool showScorePP;
        extern bool showStatusText;
        extern std::string dismissedUpdateVersion;
        extern std::unordered_set<LeaderboardElement> hiddenLeaderboardElements;
        extern PersonalBestRowMode personalBestRowMode;
        extern bool saveLocalReplays;
        extern bool enableCountryLeaderboards;
        extern std::string locationFilterMode;
        extern bool hideNAScoresFromLeaderboard;
        extern bool hasClickedScoreSaberLogo;
        extern bool hasOpenedReplayUI;
        extern bool leftHandedReplayUI;
        extern bool lockedReplayUIMode;
        extern bool replayOverrideHandedness;
        extern bool useRecordedPlayerSettings;
        extern bool shareHsvProfiles;
        extern bool publicLivePresenceOptOut;
        extern bool liveChatOverlayEnabled;
        extern bool liveChatOverlayAlwaysShow;
        extern bool liveChatOverlayGameplayEnabled;
        extern float liveChatOverlayScale;
        extern float liveChatOverlayTextScale;
        extern bool liveChatOverlayLocked;
        extern bool hasCustomLiveChatOverlayPose;
        extern float liveChatOverlayPosX;
        extern float liveChatOverlayPosY;
        extern float liveChatOverlayPosZ;
        extern float liveChatOverlayRotX;
        extern float liveChatOverlayRotY;
        extern float liveChatOverlayRotZ;
        extern std::vector<SpectatorPoseRoot> spectatorPositions;

        bool Shows(LeaderboardElement element);
        void SetShown(LeaderboardElement element, bool shown);
        void InitializeDefaults();
        void InitializeDefaultSpectatorPositions();
        void LoadSettings();
        void SaveSettings();
    }
}
