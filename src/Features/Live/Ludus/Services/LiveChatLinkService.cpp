#include "Utils/SafePtr.hpp"
#include "Features/Live/Ludus/Services/LiveChatLinkService.hpp"

#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Utils/AsyncUtils.hpp"
#include "logging.hpp"

#include <UnityEngine/Application.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstring>
#include <string_view>
#include <vector>

DEFINE_TYPE(ScoreSaber::Features::Live::Ludus::Services, LiveChatLinkService);

namespace ScoreSaber::Features::Live::Ludus::Services
{
    namespace LeaderboardStyle = ScoreSaber::Features::Leaderboards::UI::LeaderboardStyle;

    namespace
    {
        bool IsWhitespace(char c)
        {
            return c == ' ' || c == '\n' || c == '\r' || c == '\t';
        }

        bool IsBlank(std::string_view value)
        {
            for (char c : value)
            {
                if (!IsWhitespace(c))
                {
                    return false;
                }
            }
            return true;
        }

        bool IsDigits(std::string_view value)
        {
            if (value.empty())
            {
                return false;
            }
            for (unsigned char c : value)
            {
                if (!std::isdigit(c))
                {
                    return false;
                }
            }
            return true;
        }

        bool IsHex(std::string_view value, size_t start, size_t length)
        {
            if (start + length > value.size())
            {
                return false;
            }
            for (size_t i = start; i < start + length; ++i)
            {
                if (!std::isxdigit(static_cast<unsigned char>(value[i])))
                {
                    return false;
                }
            }
            return true;
        }

        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size())
            {
                return false;
            }
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }

        bool StartsWithIgnoreCase(std::string_view value, std::string_view prefix)
        {
            return value.size() >= prefix.size() && EqualsIgnoreCase(value.substr(0, prefix.size()), prefix);
        }

        std::string ToLower(std::string_view value)
        {
            std::string out(value);
            for (char& c : out)
            {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return out;
        }

        std::string ToUpper(std::string_view value)
        {
            std::string out(value);
            for (char& c : out)
            {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
            return out;
        }

        std::string CollapseSpaces(std::string_view value)
        {
            std::string result;
            result.reserve(value.size());
            bool pendingSpace = false;
            for (char c : value)
            {
                if (IsWhitespace(c))
                {
                    pendingSpace = !result.empty();
                    continue;
                }
                if (pendingSpace)
                {
                    result.push_back(' ');
                    pendingSpace = false;
                }
                result.push_back(c);
            }
            return result;
        }

        std::string_view TrimStartChars(std::string_view value, const char* chars)
        {
            while (!value.empty() && std::strchr(chars, value.front()) != nullptr)
            {
                value.remove_prefix(1);
            }
            return value;
        }

        std::string_view TrimEndChars(std::string_view value, const char* chars)
        {
            while (!value.empty() && std::strchr(chars, value.back()) != nullptr)
            {
                value.remove_suffix(1);
            }
            return value;
        }

        std::vector<std::string_view> SplitWhitespace(std::string_view value)
        {
            std::vector<std::string_view> tokens;
            size_t i = 0;
            while (i < value.size())
            {
                while (i < value.size() && IsWhitespace(value[i]))
                {
                    ++i;
                }
                size_t start = i;
                while (i < value.size() && !IsWhitespace(value[i]))
                {
                    ++i;
                }
                if (i > start)
                {
                    tokens.push_back(value.substr(start, i - start));
                }
            }
            return tokens;
        }

        std::vector<std::string_view> SplitAny(std::string_view value, const char* delimiters)
        {
            std::vector<std::string_view> parts;
            size_t i = 0;
            while (i < value.size())
            {
                while (i < value.size() && std::strchr(delimiters, value[i]) != nullptr)
                {
                    ++i;
                }
                size_t start = i;
                while (i < value.size() && std::strchr(delimiters, value[i]) == nullptr)
                {
                    ++i;
                }
                if (i > start)
                {
                    parts.push_back(value.substr(start, i - start));
                }
            }
            return parts;
        }

        bool TryParseInt(std::string_view value, int& out)
        {
            auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), out);
            return ec == std::errc() && ptr == value.data() + value.size();
        }

        std::string DefaultNameColorHex()
        {
            static const std::string hex = LeaderboardStyle::ToHtmlRgb(LeaderboardStyle::Foreground);
            return hex;
        }

        bool IsSafeColorTag(std::string_view tag)
        {
            if (EqualsIgnoreCase(tag, "</color>"))
            {
                return true;
            }
            if (tag.size() < 6 || tag.front() != '<' || tag.back() != '>')
            {
                return false;
            }

            size_t hexStart = 0;
            if (StartsWithIgnoreCase(tag, "<color=#"))
            {
                hexStart = 8;
            }
            else if (tag[1] == '#')
            {
                hexStart = 2;
            }
            else
            {
                return false;
            }

            size_t hexLength = tag.size() - 1 - hexStart;
            return (hexLength == 3 || hexLength == 4 || hexLength == 6 || hexLength == 8) && IsHex(tag, hexStart, hexLength);
        }

        std::string FormatSafeColoredName(std::string_view rawName, std::string_view fallbackColorHex)
        {
            std::string baseHex = fallbackColorHex.empty() ? DefaultNameColorHex() : std::string(fallbackColorHex);
            if (rawName.empty())
            {
                return fmt::format("<color={}><b>Unknown</b></color>", baseHex);
            }

            if (rawName.find('<') == std::string_view::npos)
            {
                return fmt::format("<color={}><b>{}</b></color>", baseHex, rawName);
            }

            std::string out;
            out.reserve(rawName.size() + 32);
            out += "<color=";
            out += baseHex;
            out += "><b>";

            int openColors = 0;
            size_t index = 0;
            while (index < rawName.size())
            {
                size_t lt = rawName.find('<', index);
                if (lt == std::string_view::npos)
                {
                    out.append(rawName.substr(index));
                    break;
                }
                if (lt > index)
                {
                    out.append(rawName.substr(index, lt - index));
                }

                size_t gt = rawName.find('>', lt + 1);
                if (gt != std::string_view::npos && gt - lt < 32)
                {
                    std::string_view tag = rawName.substr(lt, gt - lt + 1);
                    if (IsSafeColorTag(tag))
                    {
                        if (tag[1] == '/')
                        {
                            if (openColors > 0)
                            {
                                out += "</color>";
                                --openColors;
                            }
                        }
                        else
                        {
                            out.append(tag);
                            ++openColors;
                        }
                        index = gt + 1;
                        continue;
                    }
                }

                out += "<\xE2\x81\xA0";
                index = lt + 1;
            }

            while (openColors > 0)
            {
                out += "</color>";
                --openColors;
            }

            out += "</b></color>";
            return out;
        }

        ResolvedPlayerIdentity CreatePlayerIdentity(const Data::Player& player)
        {
            std::string rawName = CollapseSpaces(Paper::StringConvert::from_utf16(player.name));
            std::string plainName = LiveChatLinkService::StripDisplayMarkup(rawName);
            std::string roleColorHex = LeaderboardStyle::ToHtmlRgb(LeaderboardStyle::PlayerName(player));
            return {std::move(plainName), std::move(rawName), std::move(roleColorHex)};
        }

        bool ParseUrlHostAndPath(std::string_view token, std::string& host, std::string_view& path)
        {
            size_t schemeEnd = token.find("://");
            if (schemeEnd == std::string_view::npos)
            {
                return false;
            }
            std::string_view scheme = token.substr(0, schemeEnd);
            if (!EqualsIgnoreCase(scheme, "http") && !EqualsIgnoreCase(scheme, "https"))
            {
                return false;
            }
            size_t authorityStart = schemeEnd + 3;
            size_t pathStart = token.find_first_of("/?#", authorityStart);
            std::string_view authority = pathStart == std::string_view::npos
                ? token.substr(authorityStart)
                : token.substr(authorityStart, pathStart - authorityStart);
            if (authority.empty())
            {
                return false;
            }
            size_t colon = authority.find(':');
            if (colon != std::string_view::npos)
            {
                authority = authority.substr(0, colon);
            }
            host = ToLower(authority);
            if (pathStart == std::string_view::npos || token[pathStart] != '/')
            {
                path = {};
            }
            else
            {
                size_t pathEnd = token.find_first_of("?#", pathStart);
                path = pathEnd == std::string_view::npos
                    ? token.substr(pathStart)
                    : token.substr(pathStart, pathEnd - pathStart);
            }
            return true;
        }

        bool TryResolveScoreSaberPath(std::string_view path, std::string_view fullUrl, LiveChatLinkTarget& target)
        {
            auto parts = SplitAny(path, "/");
            for (size_t i = 0; i < parts.size(); ++i)
            {
                if (!EqualsIgnoreCase(parts[i], "map") || i + 1 >= parts.size() || !IsDigits(parts[i + 1]))
                {
                    continue;
                }
                for (size_t j = i + 2; j + 1 < parts.size(); ++j)
                {
                    if (EqualsIgnoreCase(parts[j], "difficulty") && IsDigits(parts[j + 1]))
                    {
                        target = {LiveChatLinkKind::ScoreSaberLeaderboardId, std::string(parts[i + 1]), std::string(parts[j + 1]), std::string(fullUrl)};
                        return true;
                    }
                }
                target = {LiveChatLinkKind::ScoreSaberMapId, std::string(parts[i + 1]), "", std::string(fullUrl)};
                return true;
            }
            return false;
        }

        bool TryResolveBeatSaverPath(std::string_view path, std::string_view fullUrl, LiveChatLinkTarget& target)
        {
            auto parts = SplitAny(path, "/");
            for (size_t i = 0; i < parts.size(); ++i)
            {
                if ((!EqualsIgnoreCase(parts[i], "maps") && !EqualsIgnoreCase(parts[i], "map")) || i + 1 >= parts.size())
                {
                    continue;
                }
                if (EqualsIgnoreCase(parts[i + 1], "hash") && i + 2 < parts.size())
                {
                    target = {LiveChatLinkKind::BeatSaverHash, std::string(parts[i + 2]), "", std::string(fullUrl)};
                    return true;
                }
                target = {LiveChatLinkKind::BeatSaverId, std::string(parts[i + 1]), "", std::string(fullUrl)};
                return true;
            }
            return false;
        }

        bool TryResolveUrl(std::string_view token, LiveChatLinkTarget& target)
        {
            std::string host;
            std::string_view path;
            if (!ParseUrlHostAndPath(token, host, path))
            {
                return false;
            }

            if (host.ends_with("beatsaver.com"))
            {
                return TryResolveBeatSaverPath(path, token, target);
            }

            if (!host.ends_with("scoresaber.com"))
            {
                return false;
            }

            if (TryResolveScoreSaberPath(path, token, target))
            {
                return true;
            }

            auto segments = SplitAny(token, "/?&=#:");
            for (auto segment : segments)
            {
                if (segment.size() == 40 && IsHex(segment, 0, 40))
                {
                    target = {LiveChatLinkKind::BeatSaverHash, std::string(segment), "", std::string(token)};
                    return true;
                }
            }

            target = {LiveChatLinkKind::ExternalUrl, std::string(token), "", std::string(token)};
            return true;
        }

        bool TryExtractBeatSaverId(const std::vector<std::string_view>& tokens, size_t index, std::string& id)
        {
            static constexpr const char* TokenTrimChars = ".,;:) ]}>\"";
            std::string_view raw = TrimStartChars(tokens[index], "([");
            std::string_view candidate;

            if (EqualsIgnoreCase(raw, "bsr") || EqualsIgnoreCase(raw, "bsid"))
            {
                if (index + 1 < tokens.size())
                {
                    candidate = TrimEndChars(TrimStartChars(tokens[index + 1], ":#-"), ".,;:)]}>\"");
                }
            }
            else if (StartsWithIgnoreCase(raw, "bsr") && raw.size() > 3 && (raw[3] == ':' || raw[3] == '#' || raw[3] == '-'))
            {
                candidate = TrimEndChars(TrimStartChars(raw.substr(3), ":#-"), ".,;:)]}>\"");
            }
            else if (StartsWithIgnoreCase(raw, "bsid") && raw.size() > 4 && (raw[4] == ':' || raw[4] == '#' || raw[4] == '-'))
            {
                candidate = TrimEndChars(TrimStartChars(raw.substr(4), ":#-"), ".,;:)]}>\"");
            }
            (void)TokenTrimChars;

            if (!candidate.empty() && candidate.size() <= 8 && IsHex(candidate, 0, candidate.size()))
            {
                id = std::string(candidate);
                return true;
            }
            return false;
        }
    }

    void LiveChatLinkService::ctor(
        Core::BeatSaver::BeatSaverService* beatSaver,
        Compete::Services::CompeteSongService* songService,
        LiveChatSongNavigator* songNavigator,
        LudusSessionService* ludusSession,
        Players::Services::LocalPlayerPanelSession* localPlayerPanelSession)
    {
        INVOKE_CTOR();
        _beatSaver = beatSaver;
        _songService = songService;
        _songNavigator = songNavigator;
        _ludusSession = ludusSession;
        _localPlayerPanelSession = localPlayerPanelSession;
    }

    std::string LiveChatLinkService::StripDisplayMarkup(std::string_view value)
    {
        if (value.empty())
        {
            return "";
        }

        if (value.find('<') == std::string_view::npos)
        {
            return CollapseSpaces(value);
        }

        std::string builder;
        builder.reserve(value.size());
        size_t index = 0;
        while (index < value.size())
        {
            size_t lt = value.find('<', index);
            if (lt == std::string_view::npos)
            {
                builder.append(value.substr(index));
                break;
            }
            if (lt > index)
            {
                builder.append(value.substr(index, lt - index));
            }
            size_t gt = value.find('>', lt + 1);
            if (gt != std::string_view::npos && gt > lt + 1 && gt - lt <= 129)
            {
                std::string_view inner = value.substr(lt, gt - lt);
                if (inner.find('\n') == std::string_view::npos && inner.find('\r') == std::string_view::npos)
                {
                    index = gt + 1;
                    continue;
                }
            }
            builder.push_back('<');
            index = lt + 1;
        }

        return CollapseSpaces(builder);
    }

    std::optional<LiveChatLinkTarget> LiveChatLinkService::FirstLink(const std::string& text)
    {
        if (IsBlank(text))
        {
            return std::nullopt;
        }

        auto tokens = SplitWhitespace(text);
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            std::string_view token = TrimEndChars(TrimStartChars(tokens[i], "<\"(["), ".,;:)]}>\"");
            LiveChatLinkTarget target;
            if ((StartsWithIgnoreCase(token, "https://") || StartsWithIgnoreCase(token, "http://"))
                && TryResolveUrl(token, target))
            {
                return target;
            }

            std::string bsrId;
            if (TryExtractBeatSaverId(tokens, i, bsrId))
            {
                return LiveChatLinkTarget{
                    LiveChatLinkKind::BeatSaverId,
                    bsrId,
                    "",
                    "https://beatsaver.com/maps/" + bsrId
                };
            }
        }

        return std::nullopt;
    }

    std::string LiveChatLinkService::DisplaySenderRichName(const Domain::LiveChatEntry& entry)
    {
        ResolvedPlayerIdentity identity;
        if (TryGetResolvedPlayer(entry.senderPlayerId, identity) && !IsBlank(identity.plainName))
        {
            return FormatSafeColoredName(identity.rawName, identity.roleColorHex);
        }

        std::string rawSender = CollapseSpaces(entry.senderName);
        std::string plainSender = StripDisplayMarkup(rawSender);
        if (!IsBlank(plainSender) && plainSender != "Player")
        {
            return FormatSafeColoredName(rawSender, DefaultNameColorHex());
        }

        std::string fallback = (entry.senderPlayerId.size() < 6 || !IsDigits(entry.senderPlayerId)) ? "Unknown" : "Loading player";
        return FormatSafeColoredName(fallback, DefaultNameColorHex());
    }

    std::string LiveChatLinkService::DisplayText(const Domain::LiveChatEntry& entry)
    {
        if (entry.IsChat())
        {
            return entry.text;
        }

        std::string_view text = entry.text;
        std::string_view roomSuffix;
        if (text.ends_with(" joined the room"))
        {
            roomSuffix = " joined the room";
        }
        else if (text.ends_with(" left the room"))
        {
            roomSuffix = " left the room";
        }

        if (!roomSuffix.empty())
        {
            std::string_view subject = text.substr(0, text.size() - roomSuffix.size());
            if (!subject.empty())
            {
                bool isRawId = subject.size() >= 15 && subject.size() <= 20 && IsDigits(subject);
                std::string playerName = LogPlayerName(entry, isRawId ? "" : std::string(subject), isRawId ? std::string(subject) : "");
                return playerName + std::string(roomSuffix);
            }
        }

        if (StartsWithIgnoreCase(text, "Loaded map") && text.size() > 10 && IsWhitespace(text[10]))
        {
            std::string_view remainder = text.substr(10);
            while (!remainder.empty() && IsWhitespace(remainder.front()))
            {
                remainder.remove_prefix(1);
            }
            if (remainder.size() >= 40 && IsHex(remainder, 0, 40) && (remainder.size() == 40 || IsWhitespace(remainder[40])))
            {
                std::string hash = ToUpper(remainder.substr(0, 40));
                std::string mapName = ResolvedMapName(hash);
                if (IsBlank(mapName))
                {
                    mapName = "map";
                }
                std::string suffix = CollapseSpaces(remainder.substr(40));
                return suffix.empty() ? fmt::format("Loaded {}", mapName) : fmt::format("Loaded {} {}", mapName, suffix);
            }
        }

        return StripDisplayMarkup(text);
    }

    void LiveChatLinkService::Open(const std::optional<LiveChatLinkTarget>& target, const CancellationToken& cancellationToken)
    {
        if (!target.has_value())
        {
            return;
        }

        if (target->kind == LiveChatLinkKind::ExternalUrl)
        {
            std::string url = target->url;
            Utils::Async::Main([url] {
                UnityEngine::Application::OpenURL(StringW(url));
            });
            return;
        }

        try
        {
            InvokeStatus("Resolving linked map...", false);
            auto song = SongFromTarget(*target, cancellationToken);
            if (!song.has_value() || song->Hash.empty())
            {
                InvokeStatus("Could not resolve linked map.", true);
                return;
            }

            InvokeStatus("Checking linked map...", false);
            auto selection = _songService->ResolveInstalled(&*song, cancellationToken);
            if (!selection)
            {
                InvokeStatus("Downloading linked map...", false);
                selection = _songService->ResolveOrDownload(&*song, cancellationToken);
            }

            if (!selection)
            {
                InvokeStatus("Linked map downloaded.", true);
                return;
            }

            bool roomUpdated = _ludusSession->TrySetLinkedSong(selection);
            bool focused = _songNavigator->TryFocusSong(selection, cancellationToken);
            if (focused)
            {
                InvokeStatus("Opened linked map: " + selection->name, true);
            }
            else if (roomUpdated)
            {
                InvokeStatus("Linked map ready in room: " + selection->name, true);
            }
            else
            {
                InvokeStatus("Linked map ready: " + selection->name, true);
            }
        }
        catch (const OperationCanceledException&)
        {
            throw;
        }
        catch (const std::exception& ex)
        {
            WARN("Failed to open live chat map link: {}", ex.what());
            std::string failure = ex.what()[0] != '\0' ? ex.what() : "Unknown error.";
            InvokeStatus("Map link failed: " + failure, true);
        }
    }

    std::string LiveChatLinkService::LogPlayerName(const Domain::LiveChatEntry& entry, const std::string& fallbackName, const std::string& fallbackPlayerId)
    {
        std::string senderName = StripDisplayMarkup(entry.senderName);
        if (!IsBlank(senderName) && senderName != "Ludus" && senderName != "Player")
        {
            return senderName;
        }

        const std::string& playerId = !IsBlank(fallbackPlayerId) ? fallbackPlayerId : entry.senderPlayerId;
        if (!IsBlank(playerId))
        {
            ResolvedPlayerIdentity identity;
            return TryGetResolvedPlayer(playerId, identity) && !IsBlank(identity.plainName)
                ? identity.plainName
                : "Loading player";
        }

        std::string fallback = StripDisplayMarkup(fallbackName);
        return !IsBlank(fallback) && fallback != "Player" ? fallback : "Unknown player";
    }

    std::optional<V1::LiveSongCommand> LiveChatLinkService::SongFromTarget(const LiveChatLinkTarget& target, const CancellationToken& cancellationToken)
    {
        switch (target.kind)
        {
            case LiveChatLinkKind::BeatSaverId:
                return SongFromBeatSaverId(target.value, cancellationToken);
            case LiveChatLinkKind::ScoreSaberMapId:
            case LiveChatLinkKind::ScoreSaberLeaderboardId:
                return SongFromScoreSaberMap(target, cancellationToken);
            default:
            {
                V1::LiveSongCommand cmd;
                cmd.Hash = target.value;
                return cmd;
            }
        }
    }

    V1::LiveSongCommand LiveChatLinkService::SongFromBeatSaverId(const std::string& id, const CancellationToken& cancellationToken)
    {
        cancellationToken.ThrowIfCancellationRequested();
        auto map = _beatSaver->GetMapById(id);
        V1::LiveSongCommand cmd;
        if (!map.versions.empty())
        {
            const auto& version = map.versions.front();
            cmd.Hash = version.hash;
            if (!version.diffs.empty())
            {
                cmd.Difficulty = version.diffs.front().difficulty;
                cmd.Characteristic = version.diffs.front().characteristic;
            }
        }
        return cmd;
    }

    std::optional<V1::LiveSongCommand> LiveChatLinkService::SongFromScoreSaberMap(const LiveChatLinkTarget& target, const CancellationToken& cancellationToken)
    {
        int mapId = 0;
        if (!TryParseInt(target.value, mapId))
        {
            return std::nullopt;
        }

        cancellationToken.ThrowIfCancellationRequested();
        auto map = _apiClient.GetMapById(mapId);

        const Core::Api::Generated::MapDetailsResponseLeaderboardsItem* leaderboard = nullptr;
        int leaderboardId = 0;
        if (TryParseInt(target.secondaryValue, leaderboardId))
        {
            for (const auto& item : map.Leaderboards)
            {
                if (std::abs(item.Id - static_cast<double>(leaderboardId)) < 0.5)
                {
                    leaderboard = &item;
                    break;
                }
            }
        }

        if (!IsBlank(map.Hash))
        {
            V1::LiveSongCommand cmd;
            cmd.Hash = map.Hash;
            cmd.Difficulty = Compete::Services::CompeteSongService::DifficultyName(leaderboard);
            cmd.Characteristic = Compete::Services::CompeteSongService::CharacteristicName(leaderboard);
            return cmd;
        }

        if (map.Bsid.has_value() && !IsBlank(*map.Bsid))
        {
            return SongFromBeatSaverId(*map.Bsid, cancellationToken);
        }

        return std::nullopt;
    }

    bool LiveChatLinkService::TryGetResolvedPlayer(const std::string& playerId, ResolvedPlayerIdentity& out)
    {
        if (IsBlank(playerId))
        {
            return false;
        }

        if (auto it = _players.find(playerId); it != _players.end())
        {
            out = it->second;
            return true;
        }

        if (_localPlayerPanelSession)
        {
            auto localState = _localPlayerPanelSession->CurrentState();
            if (localState.player.has_value() && localState.player->id == playerId)
            {
                out = CreatePlayerIdentity(*localState.player);
                _players[playerId] = out;
                return true;
            }
        }

        if (playerId.size() >= 6 && IsDigits(playerId) && _pendingPlayerNames.insert(playerId).second)
        {
            SafePtr<LiveChatLinkService> self(this);
            Utils::Async::Run([self, playerId] {
                if (self)
                {
                    self->ResolvePlayerName(playerId);
                }
            });
        }

        return false;
    }

    std::string LiveChatLinkService::ResolvedMapName(const std::string& hash)
    {
        if (IsBlank(hash))
        {
            return "";
        }

        if (auto it = _mapNames.find(hash); it != _mapNames.end())
        {
            return it->second;
        }

        if (_pendingMapNames.insert(hash).second)
        {
            SafePtr<LiveChatLinkService> self(this);
            Utils::Async::Run([self, hash] {
                if (self)
                {
                    self->ResolveMapName(hash);
                }
            });
        }

        return "";
    }

    void LiveChatLinkService::ResolvePlayerName(const std::string& playerId)
    {
        std::optional<Data::Player> player;
        try
        {
            player = _apiClient.GetPlayerProfile(playerId, false);
        }
        catch (const std::exception& ex)
        {
            WARN("Failed to resolve live chat player {}: {}", playerId, ex.what());
        }

        ResolvedPlayerIdentity identity = player.has_value() ? CreatePlayerIdentity(*player) : ResolvedPlayerIdentity{};
        SafePtr<LiveChatLinkService> self(this);
        Utils::Async::Main([self, playerId, identity]() {
            if (!self)
            {
                return;
            }
            self->_pendingPlayerNames.erase(playerId);
            self->_players[playerId] = identity;
            self->ResolvedTextChanged.Invoke();
        });
    }

    void LiveChatLinkService::ResolveMapName(const std::string& hash)
    {
        std::string name;
        try
        {
            auto map = _apiClient.GetMapByHash(hash);
            std::string songName = IsBlank(map.SongName) ? "map" : map.SongName;
            name = IsBlank(map.SongAuthorName) ? songName : fmt::format("{} by {}", songName, map.SongAuthorName);
        }
        catch (const std::exception& ex)
        {
            WARN("Failed to resolve live chat map {}: {}", hash, ex.what());
        }

        SafePtr<LiveChatLinkService> self(this);
        Utils::Async::Main([self, hash, name]() {
            if (!self)
            {
                return;
            }
            self->_pendingMapNames.erase(hash);
            self->_mapNames[hash] = name;
            self->ResolvedTextChanged.Invoke();
        });
    }

    void LiveChatLinkService::InvokeStatus(const std::string& status, bool autoClear)
    {
        SafePtr<LiveChatLinkService> self(this);
        Utils::Async::Main([self, status, autoClear] {
            if (self)
            {
                self->StatusChanged.Invoke(status, autoClear);
            }
        });
    }
}
