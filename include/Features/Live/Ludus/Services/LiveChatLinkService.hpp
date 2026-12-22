#pragma once
#include <System/Object.hpp>

#include "Core/Api/ScoreSaberApiClient.hpp"
#include "Core/BeatSaver/BeatSaverService.hpp"
#include "Features/Live/Cancellation.hpp"
#include "Features/Live/Compete/Services/CompeteSongService.hpp"
#include "Features/Live/Ludus/Domain/LiveChatEntry.hpp"
#include "Features/Live/Ludus/Services/LiveChatSongNavigator.hpp"
#include "Features/Live/Ludus/Services/LudusSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Utils/Event.hpp"

#include <custom-types/shared/macros.hpp>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace ScoreSaber::Features::Live::Ludus::Services
{
    enum class LiveChatLinkKind
    {
        ExternalUrl,
        BeatSaverId,
        BeatSaverHash,
        ScoreSaberMapId,
        ScoreSaberLeaderboardId
    };

    struct LiveChatLinkTarget
    {
        LiveChatLinkKind kind = LiveChatLinkKind::ExternalUrl;
        std::string value;
        std::string secondaryValue;
        std::string url;
    };

    struct ResolvedPlayerIdentity
    {
        std::string plainName;
        std::string rawName;
        std::string roleColorHex;
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Live::Ludus::Services, LiveChatLinkService, System::Object) {
    DECLARE_INSTANCE_FIELD_PRIVATE(Core::BeatSaver::BeatSaverService*, _beatSaver);
    DECLARE_INSTANCE_FIELD_PRIVATE(Compete::Services::CompeteSongService*, _songService);
    DECLARE_INSTANCE_FIELD_PRIVATE(LiveChatSongNavigator*, _songNavigator);
    DECLARE_INSTANCE_FIELD_PRIVATE(LudusSessionService*, _ludusSession);
    DECLARE_INSTANCE_FIELD_PRIVATE(Players::Services::LocalPlayerPanelSession*, _localPlayerPanelSession);
    DECLARE_CTOR(ctor,
                 Core::BeatSaver::BeatSaverService* beatSaver,
                 Compete::Services::CompeteSongService* songService,
                 LiveChatSongNavigator* songNavigator,
                 LudusSessionService* ludusSession,
                 Players::Services::LocalPlayerPanelSession* localPlayerPanelSession);

  public:
    Utils::Event<const std::string&, bool> StatusChanged;
    Utils::Event<> ResolvedTextChanged;

    std::optional<LiveChatLinkTarget> FirstLink(const std::string& text);
    std::string DisplaySenderRichName(const Domain::LiveChatEntry& entry);
    std::string DisplayText(const Domain::LiveChatEntry& entry);
    void Open(const std::optional<LiveChatLinkTarget>& target, const CancellationToken& cancellationToken);

    static std::string StripDisplayMarkup(std::string_view value);

  private:
    Core::Api::ScoreSaberApiClient _apiClient;
    std::map<std::string, ResolvedPlayerIdentity> _players;
    std::map<std::string, std::string> _mapNames;
    std::set<std::string> _pendingPlayerNames;
    std::set<std::string> _pendingMapNames;

    std::string LogPlayerName(const Domain::LiveChatEntry& entry, const std::string& fallbackName, const std::string& fallbackPlayerId);
    std::optional<V1::LiveSongCommand> SongFromTarget(const LiveChatLinkTarget& target, const CancellationToken& cancellationToken);
    V1::LiveSongCommand SongFromBeatSaverId(const std::string& id, const CancellationToken& cancellationToken);
    std::optional<V1::LiveSongCommand> SongFromScoreSaberMap(const LiveChatLinkTarget& target, const CancellationToken& cancellationToken);
    bool TryGetResolvedPlayer(const std::string& playerId, ResolvedPlayerIdentity& out);
    std::string ResolvedMapName(const std::string& hash);
    void ResolvePlayerName(const std::string& playerId);
    void ResolveMapName(const std::string& hash);
    void InvokeStatus(const std::string& status, bool autoClear);
};
