#include "Data/Private/Settings.hpp"

#include "logging.hpp"
#include "static.hpp"

#include <beatsaber-hook/shared/config/rapidjson-utils.hpp>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/document.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/stringbuffer.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/writer.h>
#include <beatsaber-hook/shared/utils/utils-functions.h>

#include <array>
#include <optional>
#include <string_view>
#include <utility>

namespace ScoreSaber::Data::Private
{
    namespace Settings
    {
        namespace
        {
            constexpr int CurrentVersion = 6;

            constexpr std::array<std::pair<LeaderboardElement, std::string_view>, 13> ElementNames = {{
                {LeaderboardElement::Flags, "Flags"},
                {LeaderboardElement::Avatars, "Avatars"},
                {LeaderboardElement::Devices, "Devices"},
                {LeaderboardElement::Accuracy, "Accuracy"},
                {LeaderboardElement::PP, "PP"},
                {LeaderboardElement::Combo, "Combo"},
                {LeaderboardElement::PersonalBest, "PersonalBest"},
                {LeaderboardElement::StatusChip, "StatusChip"},
                {LeaderboardElement::ProfileRanks, "ProfileRanks"},
                {LeaderboardElement::ProfileDevices, "ProfileDevices"},
                {LeaderboardElement::Score, "Score"},
                {LeaderboardElement::Modifiers, "Modifiers"},
                {LeaderboardElement::ScoreAge, "ScoreAge"},
            }};

            std::unordered_set<LeaderboardElement> DefaultHiddenLeaderboardElements()
            {
                return {
                    LeaderboardElement::Score,
                    LeaderboardElement::Modifiers,
                    LeaderboardElement::ScoreAge,
                };
            }

            std::string_view PersonalBestRowModeName(PersonalBestRowMode mode)
            {
                switch (mode)
                {
                    case PersonalBestRowMode::HideWhenListed: return "HideWhenListed";
                    case PersonalBestRowMode::Hidden: return "Hidden";
                    default: return "Always";
                }
            }

            std::optional<PersonalBestRowMode> ParsePersonalBestRowMode(std::string_view name)
            {
                if (name == "Always") return PersonalBestRowMode::Always;
                if (name == "HideWhenListed") return PersonalBestRowMode::HideWhenListed;
                if (name == "Hidden") return PersonalBestRowMode::Hidden;
                return std::nullopt;
            }

            std::optional<LeaderboardElement> ParseElement(std::string_view name)
            {
                for (const auto& [element, label] : ElementNames)
                {
                    if (label == name)
                        return element;
                }
                return std::nullopt;
            }

            std::string_view ElementName(LeaderboardElement element)
            {
                for (const auto& [item, label] : ElementNames)
                {
                    if (item == element)
                        return label;
                }
                return "";
            }
        }

        int fileVersion;
        std::unordered_set<std::string> ppv3Players;
        std::unordered_set<std::string> mainRealmPlayers;
        bool showLocalPlayerRank;
        bool showScorePP;
        bool showStatusText;
        std::string dismissedUpdateVersion;
        std::unordered_set<LeaderboardElement> hiddenLeaderboardElements;
        PersonalBestRowMode personalBestRowMode;
        bool saveLocalReplays;
        bool enableCountryLeaderboards;
        std::string locationFilterMode;
        bool hideNAScoresFromLeaderboard;
        bool hasClickedScoreSaberLogo;
        bool hasOpenedReplayUI;
        bool leftHandedReplayUI;
        bool lockedReplayUIMode;
        bool replayOverrideHandedness;
        bool useRecordedPlayerSettings;
        bool shareHsvProfiles;
        bool publicLivePresenceOptOut;
        bool liveChatOverlayEnabled;
        bool liveChatOverlayAlwaysShow;
        bool liveChatOverlayGameplayEnabled;
        float liveChatOverlayScale;
        float liveChatOverlayTextScale;
        bool liveChatOverlayLocked;
        bool hasCustomLiveChatOverlayPose;
        float liveChatOverlayPosX;
        float liveChatOverlayPosY;
        float liveChatOverlayPosZ;
        float liveChatOverlayRotX;
        float liveChatOverlayRotY;
        float liveChatOverlayRotZ;
        std::vector<SpectatorPoseRoot> spectatorPositions;

        bool Shows(LeaderboardElement element)
        {
            return hiddenLeaderboardElements.find(element) == hiddenLeaderboardElements.end();
        }

        void SetShown(LeaderboardElement element, bool shown)
        {
            if (shown)
                hiddenLeaderboardElements.erase(element);
            else
                hiddenLeaderboardElements.insert(element);

            if (element == LeaderboardElement::PP)
                showScorePP = shown;
        }

        void InitializeDefaults()
        {
            fileVersion = CurrentVersion;
            ppv3Players.clear();
            mainRealmPlayers.clear();
            showLocalPlayerRank = true;
            showScorePP = true;
            showStatusText = true;
            dismissedUpdateVersion.clear();
            hiddenLeaderboardElements = DefaultHiddenLeaderboardElements();
            personalBestRowMode = PersonalBestRowMode::Always;
            saveLocalReplays = true;
            enableCountryLeaderboards = true;
            locationFilterMode = "Country";
            hideNAScoresFromLeaderboard = false;
            hasClickedScoreSaberLogo = false;
            hasOpenedReplayUI = false;
            leftHandedReplayUI = false;
            lockedReplayUIMode = false;
            replayOverrideHandedness = false;
            useRecordedPlayerSettings = true;
            shareHsvProfiles = false;
            publicLivePresenceOptOut = false;
            liveChatOverlayEnabled = true;
            liveChatOverlayAlwaysShow = false;
            liveChatOverlayGameplayEnabled = true;
            liveChatOverlayScale = 1.15f;
            liveChatOverlayTextScale = 1.25f;
            liveChatOverlayLocked = false;
            hasCustomLiveChatOverlayPose = false;
            liveChatOverlayPosX = 0.0f;
            liveChatOverlayPosY = 0.0f;
            liveChatOverlayPosZ = 0.0f;
            liveChatOverlayRotX = 0.0f;
            liveChatOverlayRotY = 0.0f;
            liveChatOverlayRotZ = 0.0f;
            InitializeDefaultSpectatorPositions();
        }

        void InitializeDefaultSpectatorPositions()
        {
            spectatorPositions = {
                SpectatorPoseRoot(SpectatorPose(0, 0, -2), "Main"),
                SpectatorPoseRoot(SpectatorPose(0, 4, 0), "Bird's Eye"),
                SpectatorPoseRoot(SpectatorPose(-3, 0, 0), "Left"),
                SpectatorPoseRoot(SpectatorPose(3, 0, 0), "Right"),
            };
        }

        const rapidjson::Value* FindSetting(const rapidjson::Value& object, const char* name)
        {
            if (!object.IsObject())
                return nullptr;

            auto member = object.FindMember(name);
            return member != object.MemberEnd() ? &member->value : nullptr;
        }

        bool ReadIntSetting(const rapidjson::Document& doc, const char* name, int& value)
        {
            auto setting = FindSetting(doc, name);
            if (!setting)
                return true;
            if (!setting->IsInt())
            {
                ERROR("Invalid int setting: {:s}", name);
                return false;
            }
            value = setting->GetInt();
            return true;
        }

        bool ReadBoolSetting(const rapidjson::Document& doc, const char* name, bool& value)
        {
            auto setting = FindSetting(doc, name);
            if (!setting)
                return true;
            if (!setting->IsBool())
            {
                ERROR("Invalid bool setting: {:s}", name);
                return false;
            }
            value = setting->GetBool();
            return true;
        }

        bool ReadFloatSetting(const rapidjson::Document& doc, const char* name, float& value)
        {
            auto setting = FindSetting(doc, name);
            if (!setting)
                return true;
            if (!setting->IsNumber())
            {
                ERROR("Invalid float setting: {:s}", name);
                return false;
            }
            value = setting->GetFloat();
            return true;
        }

        bool ReadStringSetting(const rapidjson::Document& doc, const char* name, std::string& value)
        {
            auto setting = FindSetting(doc, name);
            if (!setting)
                return true;
            if (setting->IsNull())
            {
                value.clear();
                return true;
            }
            if (!setting->IsString())
            {
                ERROR("Invalid string setting: {:s}", name);
                return false;
            }
            value = setting->GetString();
            return true;
        }

        bool ReadStringSetSetting(const rapidjson::Document& doc, const char* name, std::unordered_set<std::string>& value)
        {
            auto setting = FindSetting(doc, name);
            if (!setting)
                return true;
            if (setting->IsNull())
            {
                value.clear();
                return true;
            }
            if (!setting->IsArray())
            {
                ERROR("Invalid string set setting: {:s}", name);
                return false;
            }

            std::unordered_set<std::string> parsed;
            for (const auto& entry : setting->GetArray())
            {
                if (entry.IsString())
                    parsed.insert(entry.GetString());
            }

            value = std::move(parsed);
            return true;
        }

        bool ReadHiddenElements(const rapidjson::Document& doc, bool& present)
        {
            auto setting = FindSetting(doc, "hiddenLeaderboardElements");
            if (!setting)
            {
                present = false;
                return true;
            }
            present = true;
            if (!setting->IsArray())
            {
                ERROR("Invalid hiddenLeaderboardElements setting");
                return false;
            }

            std::unordered_set<LeaderboardElement> parsed;
            for (const auto& entry : setting->GetArray())
            {
                if (entry.IsString())
                {
                    if (auto element = ParseElement(entry.GetString()); element.has_value())
                        parsed.insert(element.value());
                }
                else if (entry.IsInt())
                {
                    int raw = entry.GetInt();
                    if (raw >= 0 && raw < static_cast<int>(ElementNames.size()))
                        parsed.insert(static_cast<LeaderboardElement>(raw));
                }
            }

            hiddenLeaderboardElements = std::move(parsed);
            return true;
        }

        bool ReadPersonalBestRowMode(const rapidjson::Document& doc)
        {
            auto setting = FindSetting(doc, "personalBestRowMode");
            if (!setting)
                return true;
            if (setting->IsString())
            {
                if (auto mode = ParsePersonalBestRowMode(setting->GetString()); mode.has_value())
                {
                    personalBestRowMode = *mode;
                    return true;
                }
            }
            else if (setting->IsInt())
            {
                int raw = setting->GetInt();
                if (raw >= static_cast<int>(PersonalBestRowMode::Always) && raw <= static_cast<int>(PersonalBestRowMode::Hidden))
                {
                    personalBestRowMode = static_cast<PersonalBestRowMode>(raw);
                    return true;
                }
            }
            ERROR("Invalid personalBestRowMode setting");
            return false;
        }

        bool ReadSpectatorPositions(const rapidjson::Document& doc)
        {
            auto setting = FindSetting(doc, "spectatorPositions");
            if (!setting)
                return true;
            if (!setting->IsArray())
            {
                ERROR("Invalid spectatorPositions setting");
                return false;
            }

            std::vector<SpectatorPoseRoot> parsedPositions;
            for (auto&& position : setting->GetArray())
            {
                auto name = FindSetting(position, "name");
                auto pose = FindSetting(position, "spectatorPose");
                auto x = pose ? FindSetting(*pose, "x") : nullptr;
                auto y = pose ? FindSetting(*pose, "y") : nullptr;
                auto z = pose ? FindSetting(*pose, "z") : nullptr;

                if (!name || !name->IsString() || !x || !x->IsNumber() || !y || !y->IsNumber() || !z || !z->IsNumber())
                {
                    ERROR("Invalid spectator position setting");
                    return false;
                }

                parsedPositions.emplace_back(SpectatorPose(x->GetFloat(), y->GetFloat(), z->GetFloat()), name->GetString());
            }

            if (parsedPositions.empty())
            {
                ERROR("No spectator positions in settings");
                return false;
            }

            spectatorPositions = std::move(parsedPositions);
            return true;
        }

        void LoadSettings()
        {
            InitializeDefaults();

            if (!fileexists(Static::SETTINGS_PATH))
            {
                SaveSettings();
                return;
            }

            rapidjson::Document doc;
            auto settings_file = readfile(Static::SETTINGS_PATH);
            doc.Parse(settings_file.data(), settings_file.size());

            if (doc.HasParseError() || !doc.IsObject())
            {
                ERROR("Invalid settings file, restoring defaults");
                SaveSettings();
                return;
            }

            bool validSettings = true;
            bool hasHiddenElements = false;
            validSettings &= ReadIntSetting(doc, "fileVersion", fileVersion);
            validSettings &= ReadStringSetSetting(doc, "ppv3Players", ppv3Players);
            validSettings &= ReadStringSetSetting(doc, "mainRealmPlayers", mainRealmPlayers);
            validSettings &= ReadBoolSetting(doc, "showLocalPlayerRank", showLocalPlayerRank);
            validSettings &= ReadBoolSetting(doc, "showScorePP", showScorePP);
            validSettings &= ReadBoolSetting(doc, "showStatusText", showStatusText);
            validSettings &= ReadStringSetting(doc, "dismissedUpdateVersion", dismissedUpdateVersion);
            validSettings &= ReadHiddenElements(doc, hasHiddenElements);
            validSettings &= ReadPersonalBestRowMode(doc);
            validSettings &= ReadBoolSetting(doc, "saveLocalReplays", saveLocalReplays);
            validSettings &= ReadBoolSetting(doc, "enableCountryLeaderboards", enableCountryLeaderboards);
            validSettings &= ReadStringSetting(doc, "locationFilterMode", locationFilterMode);
            validSettings &= ReadBoolSetting(doc, "hideNAScoresFromLeaderboard", hideNAScoresFromLeaderboard);
            validSettings &= ReadBoolSetting(doc, "hasClickedScoreSaberLogo", hasClickedScoreSaberLogo);
            validSettings &= ReadBoolSetting(doc, "hasOpenedReplayUI", hasOpenedReplayUI);
            validSettings &= ReadBoolSetting(doc, "leftHandedReplayUI", leftHandedReplayUI);
            validSettings &= ReadBoolSetting(doc, "lockedReplayUIMode", lockedReplayUIMode);
            validSettings &= ReadBoolSetting(doc, "replayOverrideHandedness", replayOverrideHandedness);
            validSettings &= ReadBoolSetting(doc, "useRecordedPlayerSettings", useRecordedPlayerSettings);
            validSettings &= ReadBoolSetting(doc, "shareHsvProfiles", shareHsvProfiles);
            validSettings &= ReadBoolSetting(doc, "publicLivePresenceOptOut", publicLivePresenceOptOut);
            validSettings &= ReadBoolSetting(doc, "liveChatOverlayEnabled", liveChatOverlayEnabled);
            validSettings &= ReadBoolSetting(doc, "liveChatOverlayAlwaysShow", liveChatOverlayAlwaysShow);
            validSettings &= ReadBoolSetting(doc, "liveChatOverlayGameplayEnabled", liveChatOverlayGameplayEnabled);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayScale", liveChatOverlayScale);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayTextScale", liveChatOverlayTextScale);
            validSettings &= ReadBoolSetting(doc, "liveChatOverlayLocked", liveChatOverlayLocked);
            validSettings &= ReadBoolSetting(doc, "hasCustomLiveChatOverlayPose", hasCustomLiveChatOverlayPose);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayPosX", liveChatOverlayPosX);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayPosY", liveChatOverlayPosY);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayPosZ", liveChatOverlayPosZ);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayRotX", liveChatOverlayRotX);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayRotY", liveChatOverlayRotY);
            validSettings &= ReadFloatSetting(doc, "liveChatOverlayRotZ", liveChatOverlayRotZ);
            validSettings &= ReadSpectatorPositions(doc);

            bool migrated = false;
            if (!hasHiddenElements)
            {
                hiddenLeaderboardElements = DefaultHiddenLeaderboardElements();
                personalBestRowMode = PersonalBestRowMode::Always;
                if (!showScorePP)
                    hiddenLeaderboardElements.insert(LeaderboardElement::PP);
                migrated = true;
            }
            if (fileVersion < 6)
            {
                hiddenLeaderboardElements.insert(LeaderboardElement::Modifiers);
                hiddenLeaderboardElements.insert(LeaderboardElement::ScoreAge);
                personalBestRowMode = hiddenLeaderboardElements.find(LeaderboardElement::PersonalBest) != hiddenLeaderboardElements.end()
                    ? PersonalBestRowMode::Hidden
                    : PersonalBestRowMode::Always;
                migrated = true;
            }
            showScorePP = Shows(LeaderboardElement::PP);

            if (locationFilterMode.empty())
                locationFilterMode = "Country";
            if (spectatorPositions.empty())
                InitializeDefaultSpectatorPositions();

            if (!validSettings || migrated || fileVersion < CurrentVersion)
                SaveSettings();
        }

        void SaveSettings()
        {
            INFO("saving settings");

            fileVersion = CurrentVersion;

            rapidjson::StringBuffer s;
            rapidjson::Writer<rapidjson::StringBuffer> writer(s);

            writer.StartObject();
            writer.String("fileVersion");
            writer.Int(fileVersion);
            writer.String("ppv3Players");
            writer.StartArray();
            for (const auto& playerId : ppv3Players)
                writer.String(playerId);
            writer.EndArray();
            writer.String("mainRealmPlayers");
            writer.StartArray();
            for (const auto& playerId : mainRealmPlayers)
                writer.String(playerId);
            writer.EndArray();
            writer.String("showLocalPlayerRank");
            writer.Bool(showLocalPlayerRank);
            writer.String("showStatusText");
            writer.Bool(showStatusText);
            writer.String("dismissedUpdateVersion");
            if (dismissedUpdateVersion.empty())
                writer.Null();
            else
                writer.String(dismissedUpdateVersion);
            writer.String("hiddenLeaderboardElements");
            writer.StartArray();
            for (const auto& [element, label] : ElementNames)
            {
                if (hiddenLeaderboardElements.find(element) != hiddenLeaderboardElements.end())
                    writer.String(label.data(), static_cast<rapidjson::SizeType>(label.size()));
            }
            writer.EndArray();
            writer.String("personalBestRowMode");
            auto pbModeName = PersonalBestRowModeName(personalBestRowMode);
            writer.String(pbModeName.data(), static_cast<rapidjson::SizeType>(pbModeName.size()));
            writer.String("saveLocalReplays");
            writer.Bool(saveLocalReplays);
            writer.String("enableCountryLeaderboards");
            writer.Bool(enableCountryLeaderboards);
            writer.String("locationFilterMode");
            writer.String(locationFilterMode);
            writer.String("hideNAScoresFromLeaderboard");
            writer.Bool(hideNAScoresFromLeaderboard);
            writer.String("hasClickedScoreSaberLogo");
            writer.Bool(hasClickedScoreSaberLogo);
            writer.String("hasOpenedReplayUI");
            writer.Bool(hasOpenedReplayUI);
            writer.String("leftHandedReplayUI");
            writer.Bool(leftHandedReplayUI);
            writer.String("lockedReplayUIMode");
            writer.Bool(lockedReplayUIMode);
            writer.String("replayOverrideHandedness");
            writer.Bool(replayOverrideHandedness);
            writer.String("useRecordedPlayerSettings");
            writer.Bool(useRecordedPlayerSettings);
            writer.String("shareHsvProfiles");
            writer.Bool(shareHsvProfiles);
            writer.String("publicLivePresenceOptOut");
            writer.Bool(publicLivePresenceOptOut);
            writer.String("liveChatOverlayEnabled");
            writer.Bool(liveChatOverlayEnabled);
            writer.String("liveChatOverlayAlwaysShow");
            writer.Bool(liveChatOverlayAlwaysShow);
            writer.String("liveChatOverlayGameplayEnabled");
            writer.Bool(liveChatOverlayGameplayEnabled);
            writer.String("liveChatOverlayScale");
            writer.Double(liveChatOverlayScale);
            writer.String("liveChatOverlayTextScale");
            writer.Double(liveChatOverlayTextScale);
            writer.String("liveChatOverlayLocked");
            writer.Bool(liveChatOverlayLocked);
            writer.String("hasCustomLiveChatOverlayPose");
            writer.Bool(hasCustomLiveChatOverlayPose);
            writer.String("liveChatOverlayPosX");
            writer.Double(liveChatOverlayPosX);
            writer.String("liveChatOverlayPosY");
            writer.Double(liveChatOverlayPosY);
            writer.String("liveChatOverlayPosZ");
            writer.Double(liveChatOverlayPosZ);
            writer.String("liveChatOverlayRotX");
            writer.Double(liveChatOverlayRotX);
            writer.String("liveChatOverlayRotY");
            writer.Double(liveChatOverlayRotY);
            writer.String("liveChatOverlayRotZ");
            writer.Double(liveChatOverlayRotZ);
            writer.String("spectatorPositions");
            writer.StartArray();
            for (const auto& position : spectatorPositions)
            {
                writer.StartObject();
                writer.String("name");
                writer.String(position.name);

                writer.String("spectatorPose");
                writer.StartObject();
                writer.String("x");
                writer.Double(position.spectatorPose.x);
                writer.String("y");
                writer.Double(position.spectatorPose.y);
                writer.String("z");
                writer.Double(position.spectatorPose.z);
                writer.EndObject();

                writer.EndObject();
            }
            writer.EndArray();
            writer.EndObject();

            if (!writefile(Static::SETTINGS_PATH, s.GetString()))
                ERROR("Failed to write settings");
        }
    }

    SpectatorPose::SpectatorPose(float x, float y, float z) : x(x), y(y), z(z) {}
    SpectatorPoseRoot::SpectatorPoseRoot(SpectatorPose spectatorPose, std::string name) : name(std::move(name)), spectatorPose(spectatorPose) {}
}
