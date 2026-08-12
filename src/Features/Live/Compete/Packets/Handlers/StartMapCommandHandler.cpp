#include "Features/Live/Compete/Packets/Handlers/StartMapCommandHandler.hpp"

#include "Features/Live/Compete/Packets/Handlers/LoadSongCommandHandler.hpp"
#include "Utils/AsyncUtils.hpp"
#include "logging.hpp"

#include <fmt/format.h>

#include <stdexcept>

namespace ScoreSaber::Features::Live::Compete::Packets::Handlers
{
    using ::ScoreSaber::Live::V1::LudusCommandType;
    using ::ScoreSaber::Live::V1::LudusDownloadState;
    using ::ScoreSaber::Live::V1::LudusPlayState;
    using ::ScoreSaber::Live::V1::ServerCommand;

    namespace
    {
        bool HasTournamentRoom(ILudusServerCommandSession& session, const std::string& matchId)
        {
            auto room = session.TournamentRoom();
            return room && (matchId.empty() || matchId == room->id);
        }

        void StartMap(ILudusServerCommandSession& session, const ServerCommand& command)
        {
            if (!HasTournamentRoom(session, command.MatchId))
            {
                return;
            }

            auto cancellationToken = session.ConnectionCancellationToken();
            bool countdownBegun = false;
            try
            {
                auto room = session.TournamentRoom();
                if (room && (!room->song || !room->song->beatmapLevel))
                {
                    auto song = command.Song ? command.Song : LoadSongCommandHandler::SongCommandFromSelection(room->song);
                    if (song)
                    {
                        LoadSongCommandHandler::EnsureSongReady(session, song);
                    }
                }

                room = session.TournamentRoom();
                if (!room || !room->song || !room->song->beatmapLevel)
                {
                    throw std::runtime_error("Live room song is not ready");
                }

                int delayMs = session.GameplayLauncher()->StartDelayMs(&command);
                cancellationToken = session.BeginMapStartCountdown(command.MatchId, delayMs, cancellationToken);
                countdownBegun = true;
                session.NotifyStatusChanged(delayMs > 0 ? "Map starting soon..." : "Starting map...");
                INFO("Ludus: Starting room map {} for {}.", room->song->name, room->id);
                session.GameplayLauncher()->Start(room.get(), delayMs, cancellationToken);
                if (session.GameplayLauncher()->WaitForMapStartReady(room->id, room->song->mapHash, cancellationToken))
                {
                    session.SendPresence(LudusPlayState::InGame, LudusDownloadState::None, room->song->mapHash);
                }
            }
            catch (const OperationCanceledException&)
            {
            }
            catch (const std::exception& ex)
            {
                session.NotifyStatusChanged(fmt::format("Failed to start map: {}", ex.what()));
                WARN("Ludus: Failed to start map: {}", ex.what());
            }

            // PC finally block
            if (countdownBegun)
            {
                session.CompletePendingMapStart(command.MatchId, cancellationToken);
            }
        }
    }

    LudusCommandType StartMapCommandHandler::Type() const
    {
        return LudusCommandType::StartMap;
    }

    void StartMapCommandHandler::Handle(ILudusServerCommandSession& session, const ServerCommand& command)
    {
        // session is app-scoped in the session service, safe to capture across the worker
        Utils::Async::Run([&session, command = command] {
            StartMap(session, command);
        });
    }
}
