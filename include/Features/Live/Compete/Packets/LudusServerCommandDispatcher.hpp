#pragma once

#include "Features/Live/Compete/Packets/ILudusServerCommandSession.hpp"
#include "Features/Live/Protocol/Generated/Commands.hpp"

#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace ScoreSaber::Features::Live::Compete::Packets
{
    struct ILudusServerCommandHandler
    {
        virtual ~ILudusServerCommandHandler() = default;
        virtual ::ScoreSaber::Live::V1::LudusCommandType Type() const = 0;
        virtual void Handle(ILudusServerCommandSession& session, const ::ScoreSaber::Live::V1::ServerCommand& command) = 0;
    };

    class LudusServerCommandDispatcher
    {
      public:
        static LudusServerCommandDispatcher CreateDefault();

        void Handle(ILudusServerCommandSession& session, const std::optional<::ScoreSaber::Live::V1::ServerCommand>& command);

      private:
        explicit LudusServerCommandDispatcher(std::vector<std::unique_ptr<ILudusServerCommandHandler>> handlers);

        std::unordered_map<::ScoreSaber::Live::V1::LudusCommandType, std::unique_ptr<ILudusServerCommandHandler>> _handlers;
    };
}
